# BUG-013: ev::check watcher callback never invoked

**Теги:** IMPORTANT
**Файл:** `src/ManapiEventLoop.cpp`, `manapi::ev::callback_watcher_check`

В `callback_watcher_check` внутри `MANAPICORE_EV_TRY_CALLBACK` стоит выражение-без-эффекта
`(static_cast<check_ctx*>(s->data)->m_s);` — колбэк `cb` НИКОГДА не вызывается
(в отличие от `callback_watcher_prepare` и других, где есть `cb (...)`).

Найдено при включении `-Werror=unused-value` (строгие проверки CMake).

## Fix
```cpp
cb (static_cast<manapi::ev::internal::check_ctx *> (s->data)->m_s);
```
(сейчас поведение сохранено сознательно — этап рефакторинга имён, не логики)
