# BUG-006: string::split с пустым разделителем — UB/краш

**Теги:** CRITICAL
**Файл:** `src/ManapiString.cpp`, строки 69-80

```cpp
if (c.empty()) {
    if (cnt >= 0) n.resize(std::min(s.size(), static_cast<size_t>(cnt + 1)));
    else n.resize(s.size());
    for (std::size_t i = 0; i < s.size() && !!cnt; i++) { ... }
    n.back() = s.substr(n.size() - 1);   // <-- n может быть ПУСТОЙ
}
```

1. `split("", "")` -> `n` пустой -> `n.back()` на пустом векторе => UB/краш.
2. Семантика «последний элемент = хвост» реализована неверно: `n.back() = s.substr(n.size()-1)` использует размер вектора как позицию в строке — при `cnt < s.size()` хвост не совпадает с реальным остатком.

## Fix
Для пустого разделителя: заполнять `n[i] = s[i]`, а хвост класть отдельным `push_back(s.substr(i))` при `i < s.size()`, с guard на пустой результат.
