#include <iostream>
#include <memory>

#include <manapicore/log/ManapiInitTools.hpp>


#include <manapicore/rt/ManapiEventLoop.hpp>
#include <manapicore/log/ManapiDebug.hpp>
#include "../detail/ManapiDebug.hpp"
#include <manapicore/rt/ManapiProcess.hpp>
#include "../detail/ManapiDebug.hpp"

#if MANAPICORE_GRPC_DEPENDENCY
#   include <manapicore/ext/ManapiGrpc.hpp>
#   include "./detail/ManapiInternalGrpc.hpp"
#   include <google/protobuf/any.h>
#endif

#if MANAPICORE_OPENSSL_DEPENDENCY
#   include <openssl/ssl.h>
#   include <openssl/rand.h>
#   include <openssl/err.h>
#   include <openssl/bio.h>
#   include <openssl/engine.h>
#endif

#if MANAPICORE_CURL_DEPENDENCY
#   include <curl/curl.h>
#endif

void manapi::init_tools::ssl_library_init() {
#if MANAPICORE_OPENSSL_DEPENDENCY
        OpenSSL_add_ssl_algorithms();
        SSL_load_error_strings();
        OpenSSL_add_all_algorithms();
        ERR_load_crypto_strings();
        RAND_poll();
#endif
}

void manapi::init_tools::ev_library_init() {

}

void manapi::init_tools::curl_library_init() {
#if MANAPICORE_CURL_DEPENDENCY
    curl_global_init(CURL_GLOBAL_DEFAULT);

    // curl_version_info_data *info = curl_version_info(CURLVERSION_NOW);
    // std::cout << "curl version: " << info->version << "\n";
    // std::cout << "SSL: " << (info->features & CURL_VERSION_SSL ? "yes":"no") << "\n";
    // std::cout << "Protocols: ";
    // for (auto p = info->protocols; *p ; ++p) {
    //     std::cout << *p << " ";
    // }
    // std::cout << "\n";
#endif
}

void manapi::init_tools::init_log_trace(manapi::debug::trace_level lvl) {
    manapi::debug::set_log_trace_enabled(static_cast<int> (lvl));
}

void manapi::init_tools::enable_log_name(const char *name, bool enable) {
    manapi::debug::set_log_name_enabled(name, enable);
}

void manapi::clear_tools::clear_all() MANAPICORE_NOEXCEPT {
    clear_tools::curl_library_clear();
    clear_tools::ssl_library_clear();
    clear_tools::ev_library_clear();
}

void manapi::clear_tools::clear_thread_all() MANAPICORE_NOEXCEPT {
    clear_tools::ssl_library_thread_clear();
}

void manapi::clear_tools::ssl_library_thread_clear() MANAPICORE_NOEXCEPT {
#if MANAPICORE_OPENSSL_DEPENDENCY
    OPENSSL_thread_stop();
#endif
}

void manapi::clear_tools::ssl_library_clear() MANAPICORE_NOEXCEPT {
#if MANAPICORE_OPENSSL_DEPENDENCY
    OPENSSL_thread_stop();
    OPENSSL_cleanup();
    ENGINE_cleanup();
    CONF_modules_unload(1);
    ERR_free_strings();
    EVP_cleanup();
    sk_SSL_COMP_free(SSL_COMP_get_compression_methods());
    //SSL_COMP_free_compression_methods();
    CRYPTO_cleanup_all_ex_data();
#endif
}

void manapi::clear_tools::ev_library_clear() MANAPICORE_NOEXCEPT {

}

void manapi::clear_tools::curl_library_clear() MANAPICORE_NOEXCEPT {
#if MANAPICORE_CURL_DEPENDENCY
    curl_global_cleanup();
#endif
}
