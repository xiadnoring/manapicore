#include <manapicore/rt/ManapiEasyCancelToken.hpp>

manapi::cancel_token manapi::cancel_tokens::timeout(size_t milliseconds) {
    manapi::cancel_token token;
    token.timeout(milliseconds);
    return std::move(token);
}
