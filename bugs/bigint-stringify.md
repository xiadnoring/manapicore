# BUG-004: bigint::stringify() — отрицательный exponent, минус без нуля, фиксированный буфер

**Теги:** IMPORTANT, OVERFLOW
**Файл:** `src/ManapiBigint.cpp`, строки ~148-170

```cpp
char buf[4096];
mpf_get_str(buf, &exponent, 10, sizeof(buf)-2, this->x->m);
...
if (ret[0] == '-') exponent++;
assert(exponent >= 0);
if (ret.size() > static_cast<std::size_t>(exponent)) ... // static_cast<size_t> от отрицательного
```

1. **Отрицательный exponent** (числа с большим числом ведущих нулей, напр. `1e-30`): `assert` в Debug, а в Release `static_cast<size_t>(отрицательное)` -> гигантское значение -> `ret.insert(huge, ...)` -> `std::out_of_range`/UB.
2. **Минус без ведущего нуля**: для `-0.5` mpf даёт digits="-5", exp=0; после `exponent++` -> 1, вставка "." даёт `"-.5"` вместо `"-0.5"`.
3. **OVERFLOW/обрезка**: буфер 4096 байт — числа длиннее ~4094 цифр молча обрезаются, а exponent остаётся от полного числа -> позиция точки тоже неверна.

## Fix
Динамический буфер (по prec), корректная обработка `exponent <= 0` (вставка `"0."` + `-exponent-1` нулей) и случая знака.
