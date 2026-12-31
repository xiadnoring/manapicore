# BUG-002: bigint::operator-(long double) вызывает operator+

**Теги:** CRITICAL
**Файл:** `src/ManapiBigint.cpp`, строки ~306-308

```cpp
manapi::bigint bigint::operator-(long double oth) const {
    return bigint(*this + bigint(oth, ...)); // знак потерян: вычитание -> сложение
}
```

`a - 1.5L` даёт `a + 1.5L`. (operator- для double реализован верно.)

## Fix
```cpp
return *this - bigint(oth, prec);
```
