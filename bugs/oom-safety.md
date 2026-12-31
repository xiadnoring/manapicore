# BUG-100: OOM-safety — поведение при нехватке памяти

**Теги:** OOM, IMPORTANT

Проект заявляет устойчивость к нехватке памяти (stop-token без аллокаций при завершении), но в ядре есть дыры, при которых OOM приводит к падению/утечке вместо корректного status.

## 1. object_pool::slice — утечка буферов при OOM (src/ManapiMemoryPool.cpp:182-251)
При ошибке выделения `slice_part_t` (строки 192-204) или malloc (209, 235) возвращается `status_resource_exhausted`, но уже выделенные `char[]` буферы, привязанные к `slice_part->buff.base`, НЕ освобождаются: `slice_part_deleter` удаляет только узлы списка, не вызывая `memory_fabric()->free()` для `buff.base`. Утечка при каждом OOM.

Также в ветке `left` (строки 223, 227) используется **throwing** `new slice_part_t{}` (без nothrow) — при OOM вылетит `std::bad_alloc` вместо status, ломая контракт `status_or`.

## 2. `.unwrap()` в конструкторах/колбэках (src/std/ManapiSlice.cpp:969-973 и др.)
`slice::slice(buffer, sz)` вызывает `resize(...).unwrap()` — при OOM `unwrap()` бросает `manapi::exception` из конструктора. Все подобные `.unwrap()` в коде, где исключение не обработать (деструкторы, колбэки event loop, noexcept-функции), — потенциальный `std::terminate`. Аудит: `src/ManapiFetch.cpp:282` (`resize(...).unwrap()` внутри сетевого колбэка), `slice::to_string` (reserve + memcpy) бросит `bad_alloc` без обработки.

## 3. `slice::to_string()` возвращает пустую строку (src/std/ManapiSlice.cpp:819-828)
```cpp
std::string z; z.reserve(size); memcpy(z.data(), ...); return z;
```
`reserve` не меняет `size()` — возвращается строка с size()==0 (данные записаны мимо размера). Нужно `z.resize(size)`. (Функциональный баг, проявляется всегда, не только при OOM.)

## 4. VLA/alloca по m_count — переполнение стека (src/std/ManapiSlice.cpp:92-96)
`slice_rshift_add` делает `slice_part_t* parts[data->m_count]` (VLA) / alloca(m_count * 8). `m_count` не ограничен (тысячи частей при медленной сети) -> stack overflow, что при OOM-нагрузке (много мелких аллокаций) реалистично. Нужен heap-fallback при m_count > порога (напр. 256).

## 5. Рекурсивный deleter (src/std/ManapiSlice.cpp:431-437)
`slice_part_deleter` рекурсивно удаляет список: O(n) глубина рекурсии -> stack overflow на длинных списках (тот же вектор риска, что и п.4).

## 6. MANAPICORE_MUST_ALLOC (include/ManapiUtils.hpp:15-20)
Макрос ретраит аллокацию в вечном цикле с sleep(10ms) — при реальном OOM это зависание потока event loop без логирования и без прогресса. Стоит ограничить число ретраев и логировать.

## Рекомендации
- В `object_pool::slice` освобождать буферы через memory_fabric при ошибке и использовать nothrow-new везде.
- `to_string()`: `z.resize(size)`.
- VLA/рекурсию заменить на итеративные/heap-структуры.
- Пройтись grep по `.unwrap()` в noexcept/деструкторах/колбэках libuv.
