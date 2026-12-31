# ManapiCore — Code Review Index

Дата ревью: 2026-12-31. Область: ядро (string, math, bigint, base64, slice, memory pool, errors). docs не читался (устарел).

Теги: **CRITICAL** (неверные результаты/UB), **IMPORTANT** (падение/утечка/краевые случаи), **OOM** (поведение при нехватке памяти), **OVERFLOW** (переполнения), **OPTIMIZATION**, **CROSS-COMPILE**, **LOW**.

| ID | Файл | Модуль | Теги |
|----|------|--------|------|
| BUG-001 | bigint-comparison-inverted.md | bigint | CRITICAL |
| BUG-002 | bigint-minus-long-double.md | bigint | CRITICAL |
| BUG-003 | bigint-sqrt-root.md | bigint | IMPORTANT |
| BUG-004 | bigint-stringify.md | bigint | IMPORTANT/OVERFLOW |
| BUG-005 | string-ljust-wrong-char.md | string | IMPORTANT |
| BUG-006 | string-split-empty-sep.md | string | CRITICAL |
| BUG-007 | string-equals-dead-branches.md | string | IMPORTANT |
| BUG-008 | string-replace-empty-from.md | string | IMPORTANT |
| BUG-009 | string-tolower-ub.md | string | LOW |
| BUG-010 | base64-empty-range-ub.md | crypto/base64 | IMPORTANT |
| BUG-011 | base64-padding-validation.md | crypto/base64 | LOW |
| BUG-012 | base64-decode-calls-encode.md | crypto/base64 | CRITICAL |
| BUG-100 | oom-safety.md | memory/slice/errors | OOM, IMPORTANT |
| OPT-001 | math-random-reseed.md | math | OPTIMIZATION, LOW |
| OVERFLOW-001 | binpow-negative-exponent.md | math | OVERFLOW, CRITICAL |
| OVERFLOW-002 | slice-vla-stack.md | slice | OVERFLOW, IMPORTANT, CROSS-COMPILE |
| CROSS-001 | cross-compile-notes.md | build | CROSS-COMPILE, LOW |

---

**NOTE (API restructure):** 2026-12-31 the public API was renamed (clean break):
`context`→`runtime`, `cthread`→`loop_thread`, `object_pool`/`memory_fabric()`→`allocator`, `bytebuffer`→`buffer`,
`stoken`→`stop_token`, `ctoken`→`cancel_token`, `fetch`→`io::http_client`, `err_num`→`errc`,
`manapi::async`→`manapi::rt`, `manapi::string`→`manapi::text`, `manapi::math`→`manapi::num`, `manapi::net`→`manapi::io`, `manapi::fs`→`manapi::io::fs`.
File paths in the reports above still point to the same source files (paths unchanged), but LINE NUMBERS may have drifted — re-locate by symbol name.
