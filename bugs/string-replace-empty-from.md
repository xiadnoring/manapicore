# BUG-008: string::replace — вечный цикл при пустом `from`

**Теги:** IMPORTANT
**Файл:** `src/ManapiString.cpp`, строки 201-241

```cpp
while (cnt != 0) {
    auto it = s.find(from, start);  // from == "" всегда находит it == start
    ...
    start = it + to.size(); // to пустой -> start не растёт
    cnt--;  // при cnt < 0 (unlimited) cnt никогда не станет 0
}
```

`replace(s, "", "", -1)` — бесконечный цикл: find("") всегда успешен, start не двигается, cnt отрицательный и не достигает нуля.

## Fix
`if (from.empty()) return 0;` в начале.
