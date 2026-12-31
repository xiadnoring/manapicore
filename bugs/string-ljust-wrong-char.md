# BUG-005: string::ljust игнорирует символ-заполнитель

**Теги:** IMPORTANT
**Файл:** `src/ManapiString.cpp`, строки 16-27

```cpp
void manapi::string::ljust(std::string &str, size_t size, char c) {
    ...
    while (new_string.size() < count) {
        new_string += '0';   // <-- всегда '0', параметр c игнорируется
    }
```

`ljust(s, 5, '*')` даст `"00012"`, а не `"**123"`. Дополнительно: лишняя аллокация+копия (new_string + insert) — OPTIMIZATION.

## Fix
```cpp
str.insert(0, count, c);
```
