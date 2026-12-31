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

namespace manapi::debug {
    void set_log_trace_enabled (int value) MANAPICORE_NOEXCEPT;

    void set_log_name_enabled (const char *name, bool enabled);
}