# OPT-001: math::random64/32 пересоздают генератор на каждый вызов

**Теги:** OPTIMIZATION, LOW
**Файл:** `src/ManapiMath.cpp`

```cpp
uint64_t manapi::math::random64(...) {
    std::random_device random_dev;           // системный вызов каждый раз
    std::mt19937_64 random_ng(random_dev()); // инициализация 312-словного состояния на каждый вызов
    ...
}
```

`manapi::string::random(len)` вызывает `math::random` len раз => len системных вызовов + len инициализаций mt19937_64 (~2.5KB заполнения). Для строки в 64 символа — 64 ресида. На порядки медленнее необходимого.

## Fix
`thread_local std::mt19937_64`, инициализированный один раз. Заодно: `random_device` может бросить при отсутствии /dev/urandom — сейчас это сломает `random(char*, ..., noexcept)`.
