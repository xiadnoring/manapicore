# CROSS-001: Заметки по кросс-компиляции и портируемости

**Теги:** CROSS-COMPILE, LOW

1. **Endianness-детект в base64** (`src/crypto/ManapiBase64.cpp:41-70`): ручной список макросов (`__MIPSEB__`, `_M_PPC`, ...). Пропускает `__s390x__`, `__hppa__`, `__sparc__` (без __sun) — на них будет `#error UNKNOWN Platform`. Лучше `std::endian` (C++20) или `__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__` первым.
2. `__cplusplus >= 202100L` (`src/ManapiUtils.cpp:10`) — неверное значение: у C++23 `__cplusplus == 202302L`. Проверка `std::stacktrace` никогда не сработает. Правильно: `__cpp_lib_stacktrace` из `<version>`.
3. `ssize_t` в публичных заголовках (`include/ManapiString.hpp`: `split(..., ssize_t cnt)`) — нет на MSVC без posix-хедеров. Нужен `std::ptrdiff_t` или собственный typedef.
4. `mpf_sqrt_ui(unsigned long)` в bigint::sqrt — на Windows LLP64 long = 32 бита (см. BUG-003).
5. `mpz_set_sll`: `(int)(sll >> 32)` — сдвиг отрицательного знакового вправо implementation-defined (на всех целевых платформах арифметический, но формально); надёжнее `static_cast<int64_t>(static_cast<uint64_t>(sll) >> 32)`.
6. VLA в slice (см. OVERFLOW-002) — не поддерживается MSVC, обход через alloca тоже непереносим.
7. Для aarch64-сборки (cmake-build-aarch64) убедиться, что big-endian ветки таблиц base64 тестируются в CI (сейчас тестируется только little-endian путь).
