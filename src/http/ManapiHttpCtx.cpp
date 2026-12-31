//#include "http/ManapiHttpCtx.hpp"
//#include "../include/ManapiUtils.hpp"
//#include "../include/ManapiHttpInternal.hpp"
//
//manapi::io::http::server_ctx::server_ctx() {
//    this->m_data = std::make_unique <server_ctx::data_t>();
//    this->m_data->worker_data = std::make_shared <net::worker::worker_data_t> ();
//}
//
//manapi::status_or<std::shared_ptr<manapi::io::http::server_ctx>> manapi::io::http::server_ctx::create() MANAPICORE_NOEXCEPT {
//    try {
//        return std::shared_ptr<manapi::io::http::server_ctx>(new manapi::io::http::server_ctx());
//    }
//    catch (std::exception const &e) {
//        manapi_log_error(e.what());
//        return status_resource_exhausted();
//    }
//}
//
//manapi::io::http::server_ctx::~server_ctx() = default;
//
//manapi::io::http::server_ctx::data_t & manapi::io::http::server_ctx::storage() {
//    return *this->m_data;
//}
