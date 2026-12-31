# BUG-009: std::tolower(char) с отрицательным значением — UB

**Теги:** LOW
**Файлы:** `src/ManapiString.cpp` (equals, строки 142/143/151/158)

`std::tolower` принимает int в диапазоне unsigned char/EOF. Для `char` со знаком и байтом >= 0x80 значение отрицательное => UB (на glibc работает, на MSVC может падать в debug-assert).

## Fix
`std::tolower(static_cast<unsigned char>(c))`.
