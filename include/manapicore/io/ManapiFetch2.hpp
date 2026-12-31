#pragma once

#include <manapicore/ManapiUtils.hpp>
#include <manapicore/io/ManapiFetch.hpp>
#include <manapicore/json/ManapiJsonBuilder.hpp>
#include <manapicore/io/http/ManapiFileTransferInfo.hpp>
#include <manapicore/rt/ManapiSteadyTimer.hpp>
#include <manapicore/rt/ManapiCancelToken.hpp>
#include <manapicore/io/http/ManapiFileTransferInfo.hpp>
#include <manapicore/io/http/ManapiFormData.hpp>

#ifdef MANAPICORE_FETCH_SUPPORT

namespace manapi::io {
    class fetch2;

    manapi::future<manapi::status> fetch2_response(std::shared_ptr<manapi::io::fetch2> fetch, manapi::cancel_token token);

    class fetch2 : public std::enable_shared_from_this<fetch2> {

        friend manapi::future<manapi::status> fetch2_response(std::shared_ptr<manapi::io::fetch2> fetch, manapi::cancel_token token);

        template<typename T>
        friend manapi::future<manapi::status_or<std::shared_ptr<manapi::io::fetch2>>> fetch2_init(std::string url, manapi::json params, T body, manapi::cancel_token cancellation);

        fetch2 (std::string url);
    public:
        struct fetch_data_t;

        ~fetch2();

        static manapi::future<manapi::status_or<std::shared_ptr<fetch2>>> fetch (std::string url, manapi::json params = manapi::json::object(), cancel_token cancellation = nullptr);

        static manapi::future<manapi::status_or<std::shared_ptr<fetch2>>> fetch (std::string url, manapi::json params, form_data body, cancel_token cancellation = nullptr);

        static manapi::future<manapi::status_or<std::shared_ptr<fetch2>>> fetch (std::string url, manapi::json params, std::string body, cancel_token cancellation = nullptr);

        static manapi::future<manapi::status_or<std::shared_ptr<fetch2>>> fetch (std::string url, manapi::json params, manapi::slice_view body, cancel_token cancellation = nullptr);

        static manapi::future<manapi::status_or<std::shared_ptr<fetch2>>> fetch (std::string url, manapi::json params, std::move_only_function<ssize_t(char *, ssize_t)> body, cancel_token cancellation = nullptr);

        static manapi::future<manapi::status_or<std::shared_ptr<fetch2>>> fetch (std::string url, manapi::json params, std::move_only_function<manapi::future<ssize_t>(slice_view buffs, bool &fin)> body, cancel_token cancellation = nullptr);

        static manapi::future<manapi::status_or<std::shared_ptr<fetch2>>> fetch (std::string url, manapi::json params, http::file_transfer_info body, cancel_token cancellation = nullptr);

        MANAPICORE_NODISCARD bool ok () const MANAPICORE_NOEXCEPT;

        MANAPICORE_NODISCARD uint16_t status () const MANAPICORE_NOEXCEPT;

        std::map<std::string, std::string, std::less<>> &headers () MANAPICORE_NOEXCEPT;

        manapi::future<manapi::status> callback_async (std::move_only_function<manapi::future<ssize_t>(slice_view buffs, bool fin)> cb);

        manapi::future<manapi::status> callback_sync (std::move_only_function<ssize_t(char *buffer, std::size_t size)> cb);

        manapi::future<manapi::status_or<std::string>> text ();

        manapi::future<manapi::status_or<manapi::slice>> slice ();

        manapi::future<manapi::json_error::status_or<manapi::json>> json ();

        manapi::future<manapi::status> form (formdata_recv::onparam_cb_t cb);

        void finish () MANAPICORE_NOEXCEPT;

        bool is_processing () const;
    private:
        std::unique_ptr <fetch_data_t> m_data;
    };
}

#endif