#pragma once

#include <string>
#include <format>
#include <iostream>
#include <fstream>

#include <manapicore/rt/ManapiFuture.hpp>
#include <manapicore/ManapiErrors.hpp>
#include <manapicore/ManapiTime.hpp>
#include <manapicore/rt/ManapiRuntime.hpp>
#include <manapicore/log/ManapiLogger.hpp>
#include <manapicore/log/ManapiDebug.hpp>

namespace manapi::debug {
    void set_log_trace_enabled (int value) MANAPICORE_NOEXCEPT;

    void set_log_name_enabled (const char *name, bool enabled);

    /* internal: function-name logging (not part of the public API) */
    void flogit(log_level type, const char* file, const char *func, int line, const char *name, const char* fmt, ...) MANAPICORE_NOEXCEPT;

    void flogit(log_level type, const char* file, const char *func, int line, const char *name, int level, const char* fmt, ...) MANAPICORE_NOEXCEPT;
}

/* internal: no-LOGNAME variants */
#define manapi_log_trace2(...) manapi::debug::logit(manapi::debug::LOG_TRACE, __FILE__, __LINE__, __VA_ARGS__)
#define manapi_log_trace_hard2(...) manapi::debug::logit(manapi::debug::LOG_TRACE, __FILE__, __LINE__, manapi::debug::LOG_TRACE_HARD, __VA_ARGS__)
#define manapi_log_debug2(...) manapi::debug::logit(manapi::debug::LOG_DEBUG, __FILE__, __LINE__, __VA_ARGS__)
#define manapi_log_info2(...)  manapi::debug::logit(manapi::debug::LOG_INFO,  __FILE__, __LINE__, __VA_ARGS__)
#define manapi_log_warn2(...)  manapi::debug::logit(manapi::debug::LOG_WARN,  __FILE__, __LINE__, __VA_ARGS__)
#define manapi_log_error2(...) manapi::debug::logit(manapi::debug::LOG_ERROR, __FILE__, __LINE__, __VA_ARGS__)
#define manapi_log_fatal2(...) manapi::debug::logit(manapi::debug::LOG_FATAL, __FILE__, __LINE__, __VA_ARGS__)

/* internal: function-name variants */
#ifdef _MSC_VER
#   define manapi_log_ferror(...) manapi::debug::flogit(manapi::debug::LOG_ERROR, __FILE__, __FUNCTION__, __LINE__, LOGNAME,__VA_ARGS__)
#   define manapi_log_ftrace(...) manapi::debug::flogit(manapi::debug::LOG_TRACE, __FILE__, __FUNCTION__, __LINE__, LOGNAME,__VA_ARGS__)
#   define manapi_log_finfo(...) manapi::debug::flogit(manapi::debug::LOG_INFO, __FILE__, __FUNCTION__, __LINE__, LOGNAME,__VA_ARGS__)
#   define manapi_log_fwarn(...) manapi::debug::flogit(manapi::debug::LOG_WARN, __FILE__, __FUNCTION__, __LINE__, LOGNAME,__VA_ARGS__)
#   define manapi_log_fdebug(...) manapi::debug::flogit(manapi::debug::LOG_DEBUG, __FILE__, __FUNCTION__, __LINE__, LOGNAME,__VA_ARGS__)
#   define manapi_log_ffatal(...) manapi::debug::flogit(manapi::debug::LOG_FATAL, __FILE__, __FUNCTION__, __LINE__, LOGNAME,__VA_ARGS__)
#else
#   define manapi_log_ferror(...) manapi::debug::flogit(manapi::debug::LOG_ERROR, __FILE__, __func__, __LINE__, LOGNAME,__VA_ARGS__)
#   define manapi_log_ftrace(...) manapi::debug::flogit(manapi::debug::LOG_TRACE, __FILE__, __func__, __LINE__, LOGNAME,__VA_ARGS__)
#   define manapi_log_finfo(...) manapi::debug::flogit(manapi::debug::LOG_INFO, __FILE__, __func__, __LINE__, LOGNAME,__VA_ARGS__)
#   define manapi_log_fwarn(...) manapi::debug::flogit(manapi::debug::LOG_WARN, __FILE__, __func__, __LINE__, LOGNAME,__VA_ARGS__)
#   define manapi_log_fdebug(...) manapi::debug::flogit(manapi::debug::LOG_DEBUG, __FILE__, __func__, __LINE__, LOGNAME,__VA_ARGS__)
#   define manapi_log_ffatal(...) manapi::debug::flogit(manapi::debug::LOG_FATAL, __FILE__, __func__, __LINE__, LOGNAME,__VA_ARGS__)
#endif
