#pragma once
#include <manapicore/rt/ManapiCancelToken.hpp>

namespace manapi::cancel_tokens {
    manapi::cancel_token timeout (size_t milliseconds = 500);
}
