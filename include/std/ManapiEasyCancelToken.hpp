#pragma once
#include "./ManapiCancelToken.hpp"

namespace manapi::ctokens {
    manapi::cancel_token timeout (size_t milliseconds = 500);
}
