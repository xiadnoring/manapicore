#!/bin/bash
# API rename codemod for libmanapicore (clean break).
# Ordered rules: most specific first. Word-boundary where safe.
set -u

FILES=$(find include src tests examples modules -type f \( -name '*.hpp' -o -name '*.cpp' -o -name '*.ipp' -o -name '*.cppm' -o -name '*.h' \) 2>/dev/null)

apply() { # $1 = sed expression
    sed -i -E "$1" $FILES
}

# --- namespace moves (qualified refs first, then namespace decls) ---
apply 's/manapi::async::internal/manapi::rt::internal/g'
apply 's/manapi::async::/manapi::rt::/g'
apply 's/namespace manapi::async\b/namespace manapi::rt/g'
apply 's/namespace async::internal/namespace rt::internal/g'
apply 's/namespace async\b/namespace rt/g'
apply 's/\basync::/rt::/g'

apply 's/manapi::string::/manapi::text::/g'
apply 's/namespace manapi::string\b/namespace manapi::text/g'
apply 's/\bstring::equals\b/text::equals/g'
apply 's/\bstring::random\b/text::random/g'

apply 's/manapi::math::/manapi::num::/g'
apply 's/namespace manapi::math\b/namespace manapi::num/g'
apply 's/\bmath::random/num::random/g'
apply 's/\bmath::binpow\b/num::binpow/g'

apply 's/crypto::base64_/text::base64_/g'
apply 's/namespace manapi::crypto::base64/namespace manapi::text::base64/g'
apply 's/manapi::crypto::base64_encode/manapi::text::base64_encode/g'
apply 's/manapi::crypto::base64_decode/manapi::text::base64_decode/g'
apply 's/namespace manapi::crypto \{/namespace manapi::text {/g'

apply 's/manapi::fs::/manapi::io::fs::/g'
apply 's/namespace manapi::fs\b/namespace manapi::io::fs/g'
apply 's/\bfs::path\b/io::fs::path/g'

apply 's/manapi::net::fetch_formdata/manapi::io::form_data/g'
apply 's/manapi::net::fetch\b/manapi::io::http_client/g'
apply 's/manapi::net::/manapi::io::/g'
apply 's/namespace manapi::net\b/namespace manapi::io/g'
apply 's/\bnet::fetch\b/net::http_client/g'
apply 's/\bnet::formdata\b/net::form_data/g'
apply 's/\bfetch::/http_client::/g'
apply 's/\bclass fetch\b/class http_client/g'
apply 's/\bfetch_formdata\b/form_data/g'

# --- class / function renames ---
apply 's/\bmanapi::context\b/manapi::runtime/g'
apply 's/\bcontext::/runtime::/g'
apply 's/\bclass context\b/class runtime/g'
apply 's/\bcthread\b/loop_thread/g'
apply 's/\bstoken\b/stop_token/g'
apply 's/\bctoken\b/cancel_token/g'
apply 's/\bbytebuffer\b/buffer/g'
apply 's/\bobject_pool\b/allocator/g'
apply 's/\bmemory_fabric\b/allocator/g'
apply 's/\bshared_memory_fabric\b/shared_allocator/g'
apply 's/\bethread_pool\b/task_pool/g'
apply 's/\bmthread_pool\b/worker_pool/g'
apply 's/\berr_num\b/errc/g'
apply 's/\bjson_err_num\b/json_errc/g'
apply 's/\bgbs\b/block_signals/g'
apply 's/\bthreadpoolfs\b/set_fs_threadpool_size/g'

echo "codemod done"
