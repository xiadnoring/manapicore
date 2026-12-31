# BUG-010: base64 encode/decode — UB на пустых/краевых входах

**Теги:** IMPORTANT
**Файл:** `src/crypto/ManapiBase64.cpp`

1. `encode_into`: `reinterpret_cast<const uint8_t*>(&*begin)` — для пустого диапазона `*begin` разыменовывает end/nullptr (для string_view с data()==nullptr это разыменование nullptr). Аналогично `&encoded[0]` при encoded.empty() — `operator[]` с индексом 0 на пустом векторе = UB.
2. `decode_into`: `&base64Text[0]` — для пустого входа есть ранний return, ок; но общий паттерн `&vec[0]` на потенциально пустом буфере стоит заменить на `.data()`.

## Fix
```cpp
const uint8_t* bytes = binarytextsize ? reinterpret_cast<const uint8_t*>(&*begin) : nullptr;
char* curr = encodedsize ? reinterpret_cast<char*>(encoded.data()) : nullptr;
```
(`data()` у вектора/строки валиден и для пустого.)
