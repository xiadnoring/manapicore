# BUG-001: bigint — инвертированные операторы сравнения и !=

**Теги:** CRITICAL
**Файл:** `src/ManapiBigint.cpp`

## Проблема
```cpp
bool bigint::operator!=(const bigint &oth) const { return *this == oth; }      // ~строка 460
bool bigint::operator> (const bigint &oth) const { return mpf_cmp(...) < 0; }  // ~строка 480
bool bigint::operator< (const bigint &oth) const { return mpf_cmp(...) > 0; }  // ~строка 500
```

1. `operator!=` возвращает результат `==` — инверсия: `a != b` истинно, когда a == b.
2. `operator>` возвращает `cmp < 0` (это «меньше»), `operator<` — «больше». Все сравнения перевёрнуты.

Из-за инверсии `>`/`<` составные `>=`/`<=` (`*this == oth || *this > oth`) тоже дают мусор: `a >= b` истинно при a<b и a==b, ложно при a>b.

## Воспроизведение
```cpp
manapi::bigint a(5), b(3);
assert(a > b);  // FAIL: вернёт false
assert(a != b); // FAIL: вернёт false
```

## Fix
`operator!=` → `return !(*this == oth);`; `>` → `mpf_cmp(...) > 0`; `<` → `mpf_cmp(...) < 0`.
