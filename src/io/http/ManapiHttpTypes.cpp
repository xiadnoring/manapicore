#include <manapicore/io/http/ManapiHttpTypes.hpp>
#include "../../detail/ManapiUtils.hpp"

static const std::map<uint16_t, std::string_view> status_to_string_map = {
    {100, manapi::io::http::S_CONTINUE_100},
    {101, manapi::io::http::S_SWITCHING_PROTOCOLS_101},
    {102, manapi::io::http::S_PROCESSING_102},
    {103, manapi::io::http::S_EARLY_HINTS_103},

    {200, manapi::io::http::S_OK_200},
    {201, manapi::io::http::S_CREATED_201},
    {202, manapi::io::http::S_ACCEPTED_202},
    {203, manapi::io::http::S_NON_AUTHORITATIVE_INFORMATION_203},
    {204, manapi::io::http::S_NO_CONTENT_204},
    {205, manapi::io::http::S_RESET_CONTENT_205},
    {206, manapi::io::http::S_PARTIAL_CONTENT_206},
    {207, manapi::io::http::S_MULTI_STATUS_207},
    {208, manapi::io::http::S_ALREADY_REPORTED_208},
    {226, manapi::io::http::S_IM_USED_226},

    {300, manapi::io::http::S_MULTIPLE_CHOICES_300},
    {301, manapi::io::http::S_MOVED_PERMANENTLY_301},
    {302, manapi::io::http::S_FOUND_302},
    {303, manapi::io::http::S_SEE_OTHER_303},
    {304, manapi::io::http::S_NOT_MODIFIED_304},
    {305, manapi::io::http::S_USE_PROXY_305},
    {307, manapi::io::http::S_TEMPORARY_REDIRECT_307},
    {308, manapi::io::http::S_PERMANENT_REDIRECT_308},

    {400, manapi::io::http::S_BAD_REQUEST_400},
    {401, manapi::io::http::S_UNAUTHORIZED_401},
    {402, manapi::io::http::S_PAYMENT_REQUIRED_402},
    {403, manapi::io::http::S_FORBIDDEN_403},
    {404, manapi::io::http::S_NOT_FOUND_404},
    {405, manapi::io::http::S_METHOD_NOT_ALLOWED_405},
    {406, manapi::io::http::S_NOT_ACCEPTABLE_406},
    {407, manapi::io::http::S_PROXY_AUTHENTICATION_REQUIRED_407},
    {408, manapi::io::http::S_REQUEST_TIMEOUT_408},
    {409, manapi::io::http::S_CONFLICT_409},
    {410, manapi::io::http::S_GONE_410},
    {411, manapi::io::http::S_LENGTH_REQUIRED_411},
    {412, manapi::io::http::S_PRECONDITION_FAILED_412},
    {413, manapi::io::http::S_PAYLOAD_TOO_LARGE_413},
    {414, manapi::io::http::S_URI_TOO_LONG_414},
    {415, manapi::io::http::S_UNSUPPORTED_MEDIA_TYPE_415},
    {416, manapi::io::http::S_RANGE_NOT_SATISFIABLE_416},
    {417, manapi::io::http::S_EXPECTATION_FAILED_417},
    {418, manapi::io::http::S_IM_A_TEAPOT_418},
    {419, manapi::io::http::S_AUTHENTICATION_TIMEOUT_419},
    {421, manapi::io::http::S_MISDIRECTED_REQUEST_421},
    {422, manapi::io::http::S_UNPROCESSABLE_ENTITY_422},
    {423, manapi::io::http::S_LOCKED_423},
    {424, manapi::io::http::S_FAILED_DEPENDENCY_424},
    {425, manapi::io::http::S_TOO_EARLY_425},
    {426, manapi::io::http::S_UPGRADE_REQUIRED_426},
    {428, manapi::io::http::S_PRECONDITION_REQUIRED_428},
    {429, manapi::io::http::S_TOO_MANY_REQUESTS_429},
    {431, manapi::io::http::S_REQUEST_HEADER_FIELDS_TOO_LARGE_431},
    {449, manapi::io::http::S_RETRY_WITH_449},
    {451, manapi::io::http::S_UNAVAILABLE_FOR_LEGAL_REASONS_451},
    {499, manapi::io::http::S_CLIENT_CLOSED_REQUEST_499},

    {500, manapi::io::http::S_INTERNAL_SERVER_ERROR_500},
    {501, manapi::io::http::S_NOT_IMPLEMENTED_501},
    {502, manapi::io::http::S_BAD_GATEWAY_502},
    {503, manapi::io::http::S_SERVICE_UNAVAILABLE_503},
    {504, manapi::io::http::S_GATEWAY_TIMEOUT_504},
    {505, manapi::io::http::S_HTTP_VERSION_NOT_SUPPORTED_505},
    {506, manapi::io::http::S_VARIANT_ALSO_NEGOTIATES_506},
    {507, manapi::io::http::S_INSUFFICIENT_STORAGE_507},
    {508, manapi::io::http::S_LOOP_DETECTED_508},
    {509, manapi::io::http::S_BANDWIDTH_LIMIT_EXCEEDED_509},
    {510, manapi::io::http::S_NOT_EXTENDED_510},
    {511, manapi::io::http::S_NETWORK_AUTHENTICATION_REQUIRED_511},
    {520, manapi::io::http::S_UNKNOWN_ERROR_520},
    {521, manapi::io::http::S_WEB_SERVER_IS_DOWN_521},
    {522, manapi::io::http::S_CONNECTION_TIMED_OUT_522},
    {523, manapi::io::http::S_ORIGIN_IS_UNREACHABLE_523},
    {524, manapi::io::http::S_TIMEOUT_OCCURRED_524},
    {525, manapi::io::http::S_SSL_HANDSHAKE_FAILED_525},
    {526, manapi::io::http::S_INVALID_SSL_CERTIFICATE_526}
};

manapi::status_or<std::string_view> manapi::io::http::status_to_string(uint16_t status) {
    auto const it = status_to_string_map.find(status);
    if (it != status_to_string_map.end())
        return it->second;

    return status_not_found("http:Status not found");
}
