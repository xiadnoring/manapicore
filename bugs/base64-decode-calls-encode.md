# BUG-012: base64_decode() вызывает encode_into() вместо decode_into()

**Теги:** CRITICAL
**Файл:** `src/crypto/ManapiBase64.cpp`, строка 694

```cpp
manapi::status_or<std::string> manapi::crypto::base64_decode(std::string_view data) {
    try {
        return base64::encode_into<std::string>(data);   // <-- КОПИПАСТ: должен быть decode_into
    }
```

Публичный «декодер» на самом деле **кодирует** вход повторно: `base64_decode("Hello")` возвращает `"SGVsbG8="`. Вся валидация (кратность 4, padding, недопустимые символы) не выполняется — декодер принимает любой мусор. Затрагивает всё, что использует base64 (токены, ключи, HTTP-заголовки).

## Fix
```cpp
return base64::decode_into<std::string>(data);
```

## Тест
`tests/test_review_regress.cpp`: `base64.decode_is_actually_encode_documented` и соседние `*_documented` — переворачивать при фиксе.
