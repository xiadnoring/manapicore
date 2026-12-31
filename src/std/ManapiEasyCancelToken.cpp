#include <manapicore/rt/ManapiEasyCancelToken.hpp>

manapi::cancel_token manapi::ctokens::timeout(size_t milliseconds) {
    manapi::cancel_token token;
    token.timeout(milliseconds);
    return std::move(token);
}
