#pragma once

#include <manapicore/ManapiUtils.hpp>

namespace manapi::debug {

    typedef enum {
        LOG_TRACE,
        LOG_DEBUG,
        LOG_INFO,
        LOG_WARN,
        LOG_ERROR,
        LOG_FATAL
    } log_level;

    typedef enum {
        LOG_TRACE_NONE = 0,
        LOG_TRACE_HIGH,
        LOG_TRACE_MEDIUM,
        LOG_TRACE_LOW,
        LOG_TRACE_HARD
    } trace_level;

    void logit(log_level type, const char* file, int line, const char *name, const char* fmt, ...) MANAPICORE_NOEXCEPT;

    void logit(log_level type, const char* file, int line, const char *name, int level, const char* fmt, ...) MANAPICORE_NOEXCEPT;

#ifndef LOGNAME
#   define LOGNAME "manapicore"
#endif

    // Convenience macros
#define manapi_log_trace(...) manapi::debug::logit(manapi::debug::LOG_TRACE, __FILE__, __LINE__, LOGNAME, __VA_ARGS__)
#define manapi_log_trace_hard(...) manapi::debug::logit(manapi::debug::LOG_TRACE, __FILE__, __LINE__, LOGNAME, manapi::debug::LOG_TRACE_HARD, __VA_ARGS__)
#define manapi_log_debug(...) manapi::debug::logit(manapi::debug::LOG_DEBUG, __FILE__, __LINE__, LOGNAME, __VA_ARGS__)
#define manapi_log_info(...)  manapi::debug::logit(manapi::debug::LOG_INFO,  __FILE__, __LINE__, LOGNAME, __VA_ARGS__)
#define manapi_log_warn(...)  manapi::debug::logit(manapi::debug::LOG_WARN,  __FILE__, __LINE__, LOGNAME, __VA_ARGS__)
#define manapi_log_error(...) manapi::debug::logit(manapi::debug::LOG_ERROR, __FILE__, __LINE__, LOGNAME, __VA_ARGS__)
#define manapi_log_fatal(...) manapi::debug::logit(manapi::debug::LOG_FATAL, __FILE__, __LINE__, LOGNAME, __VA_ARGS__)
}
