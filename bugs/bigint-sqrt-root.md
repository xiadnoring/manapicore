# BUG-003: bigint::sqrt() и root() не считают то, что заявлено

**Теги:** IMPORTANT
**Файл:** `src/ManapiBigint.cpp`, строки ~240-252

```cpp
bigint bigint::root(uint32_t oth) const {
    ...
    mpf_pow_ui(n.x->m, this->x->m, oth);   // это ВОЗВЕДЕНИЕ в степень, а не корень
    return n;
}

bigint bigint::sqrt(uint32_t oth) const {
    bigint n = *this;
    mpf_sqrt_ui(n.x->m, oth);   // игнорирует *this! считает sqrt(oth)
    return n;
}
```

1. `root(n)` возвращает `*this^n` вместо корня n-й степени.
2. `sqrt(x)` полностью игнорирует значение объекта и возвращает sqrt(x) от аргумента-параметра; кроме того `mpf_sqrt_ui` принимает `unsigned long` — на Windows (LLP64, long = 32 бита) значения > 4e9 обрежутся (CROSS-COMPILE).

## Fix
`sqrt()`: `mpf_sqrt(n.x->m, this->x->m)`; `root`: `mpf_root(n.x->m, this->x->m, oth)`.
