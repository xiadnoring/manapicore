# OVERFLOW-002: slice_rshift_add — VLA/alloca по неограниченному m_count

**Теги:** OVERFLOW, IMPORTANT, CROSS-COMPILE
**Файл:** `src/std/ManapiSlice.cpp`, строки 92-96

```cpp
#ifdef _MSC_VER
  parts = alloca(sizeof(...) * data->m_count);
#else
  slice_part_t* parts[data->m_count]; // VLA
#endif
```

`m_count` не ограничен (число частей slice при потоковой загрузке данных растёт неограниченно). VLA/alloca в стеке -> stack overflow (в т.ч. потенциально эксплуатируемое при обработке сетевых данных). VLA — нестандартное расширение (clang с -Werror=vla откажется собирать; MSVC-ветка с alloca не проверяет переполнение стека).

Дополнительно (CROSS-COMPILE): сравнения `size_t` с `decltype(buff.len)` (знаковое) в строках 75/81 — warnings на MSVC; `ssize_t` в публичном API (ManapiString.hpp) отсутствует на Windows.

## Fix
Порог: если m_count <= 256 — VLA, иначе heap (std::vector) или второй проход без массива.
