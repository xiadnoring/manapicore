# OVERFLOW-001: math::binpow — вечный цикл при n<0 и UB переполнения

**Теги:** OVERFLOW, CRITICAL
**Файл:** `src/ManapiMath.cpp`, строки 6-16

```cpp
int64_t manapi::math::binpow(int64_t a, int n) {
    int64_t res = 1;
    while (n != 0) {
        if (n & 1) res = res * a;   // signed overflow = UB
        a = a * a;                  // UB при переполнении
        n >>= 1;
    }
```

1. **n < 0**: для отрицательного n `n >>= 1` сходится к -1, а `-1 >> 1 == -1` — вечный цикл (binpow(2,-1) зависает).
2. **Переполнение**: `res*a`, `a*a` — signed overflow = UB (UBSan ловит на binpow(3, 40)).

## Fix
```cpp
if (n < 0) return 0; /* или исключение/статус */
uint64_t ua = a, res = 1; ...
```
