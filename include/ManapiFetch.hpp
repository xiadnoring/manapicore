#pragma once

#include "./ManapiUtils.hpp"

#if MANAPICORE_CURL_DEPENDENCY
# define MANAPICORE_FETCH_SUPPORT

# include <string>
# include <vector>
# include <map>
# include <functional>

# include "./json/ManapiJson.hpp"
# include "./http/ManapiHttpRequest.hpp"
# include "./std/ManapiParallelRun.hpp"
# include "./http/ManapiFileTransferInfo.hpp"
# include "./std/ManapiCancelToken.hpp"

namespace manapi::io {
   class http_client;

   std::size_t curl_header_handler (char *buffer, size_t size, size_t n_items, void *userdata);

   std::size_t curl_write_handler (char *buffer, size_t size, size_t nitems, void *user_p);

   std::size_t curl_read_handler (char *buffer, std::size_t size, std::size_t nitems, void *user_p);

    /**
     * A Fetch FormData interface to work with the Fetch and Fetch2 API.
     * Based on the curl formdata
     */
    class form_data {
    public:
        struct multipart_param_value_file {
            std::move_only_function<size_t (void *buff, size_t size)> callback;
            std::size_t filesize;
        };

        enum multipart_param_type {
            PARAM_DEFAULT = 0,
            PARAM_FILE ,
            PARAM_CALLBACK
        };

        struct multipart_param_value {
            std::string strdata{};
            multipart_param_value_file filedata{};
            multipart_param_type type = PARAM_DEFAULT;
        };

        typedef std::map <std::string, multipart_param_value> tdata;

        /**
         * initialize http_client formdata
         */
        form_data();

        /**
         * deconstructor http_client formdata
         */
        ~form_data();

        form_data(form_data &&fd) MANAPICORE_NOEXCEPT;

        form_data &operator=(form_data &&fd) MANAPICORE_NOEXCEPT;

        /**
         * send the plain field
         *
         * @param name the plain field name
         * @param value the plain field value
         */
        manapi::status set_text (std::string name, std::string value) MANAPICORE_NOEXCEPT;

        /**
         * send the file by its filepath
         *
         * @param name the file field name
         * @param filepath the file path
         */
        manapi::status set_file (std::string name, std::string filepath) MANAPICORE_NOEXCEPT;

        /**
         * set the callback
         *
         * @param name the callback field name
         * @param size the data size
         * @param cb the callback
         */
        manapi::status set_callback (std::string name, std::size_t size, std::move_only_function<size_t (void *buff, size_t buff_size)> cb) MANAPICORE_NOEXCEPT;

        /**
         * clear current state
         */
        void clear () MANAPICORE_NOEXCEPT;

        /**
         * get the first field
         *
         * @return the first field
         */
        tdata::iterator begin() MANAPICORE_NOEXCEPT;

        /**
         * get the field boundary
         *
         * @return the field boundary
         */
        tdata::iterator end() MANAPICORE_NOEXCEPT;
    private:
        /**
         * storage
         */

        tdata mdata;
    };

    /**
     * Fetch API for C++. Based on cURL
     */
    class http_client : public std::enable_shared_from_this <http_client> {
        friend std::size_t curl_header_handler (char *buffer, size_t size, size_t n_items, void *userdata);
        friend std::size_t curl_write_handler (char *buffer, size_t size, size_t nitems, void *user_p);
        friend std::size_t curl_read_handler (char *buffer, std::size_t size, std::size_t nitems, void *user_p);

        http_client(std::string url);
    public:
        struct data_t;

        enum option_type {
            OPTION_HTTP1_1,
            OPTION_HTTP2,
            OPTION_HTTP3,
            OPTION_ALPN,
            OPTION_VERBOSE,
            OPTION_TCP_NO_DELAY,
            OPTION_VERIFY_HOST,
            OPTION_VERIFY_PEER,
            OPTION_TIMEOUT
        };

        ~http_client();

        manapi::status init (std::string url);

        /**
         * Initialize Fetch API
         *
         * @param url the site URL
         * @param cancellation the cancellation token
         */
        static manapi::status_or<std::shared_ptr<http_client>> create (std::string url) MANAPICORE_NOEXCEPT;

        /**
         * Set the sync callback to recv body from the request
         *
         * @param handler the callback
         */
        manapi::status recv_body(std::move_only_function<ssize_t(char *, std::size_t)> handler) MANAPICORE_NOEXCEPT;

        /**
         * Set the async callback to recv body from the request
         *
         * @param handler the callback
         */
        manapi::status recv_async_body(std::move_only_function<manapi::future<ssize_t>(manapi::slice_view buffs, bool fin)> handler) MANAPICORE_NOEXCEPT;

        /**
         * Set the sync callback to recv headers from the request
         *
         * @param handler the callback
         */
        manapi::status recv_headers (std::move_only_function<bool(const std::shared_ptr<manapi::io::http_client> &)> handler) MANAPICORE_NOEXCEPT;

        /**
         * Set the async callback to recv headers from the request
         *
         * @param handler the callback
         */
        manapi::status recv_async_headers (std::move_only_function<manapi::future<bool>(const std::shared_ptr<manapi::io::http_client> &)> handler) MANAPICORE_NOEXCEPT;

        /**
         * Set the formdata to send it with the response
         *
         * @param params the form data
         */
        manapi::status send_body (form_data params) MANAPICORE_NOEXCEPT;

        /**
         * Set the method for the response
         *
         * @param method the HTTP method
         */
        manapi::status method (std::string_view method) MANAPICORE_NOEXCEPT;

        /**
         * Set the string data to send it with the response
         *
         * @param data the string data
         */
        manapi::status send_body (std::string data) MANAPICORE_NOEXCEPT;

        /**
         * Set the string data to send it with the response
         *
         * @param data the string data
         */
        manapi::status send_body (manapi::slice_view data) MANAPICORE_NOEXCEPT;

        manapi::status send_content_length ( int64_t length ) MANAPICORE_NOEXCEPT;

        /**
         * Set the file data to send it with the response
         *
         * @param file_info the file data
         * @return the future with the status which returns OK if there's no error, otherwise it returns InvalidArgument
         */
        manapi::future<status> send_body (http::file_transfer_info file_info);

        /**
         * Set the async callback to send body with the response
         *
         * @param handler the async callback
         */
        manapi::status send_async_body (std::move_only_function<manapi::future<ssize_t>(slice_view buffs, bool &fin)> handler) MANAPICORE_NOEXCEPT;

        /**
         * Set the sync callback to send body with the response
         *
         * @param handler the sync callback
         */
        manapi::status send_body (std::move_only_function<ssize_t(char *, std::size_t)> handler) MANAPICORE_NOEXCEPT;

        /**
         * Set the header for the response
         *
         * @param headers the headers
         */
        manapi::status send_header (std::string_view key, std::string_view value) MANAPICORE_NOEXCEPT;

        /**
         * set an option
         * @param type option type
         * @param value option value
         * @return the result
         */
        manapi::status option (option_type type, int32_t value) MANAPICORE_NOEXCEPT;

        /**
         * Get a custom cURL object for custom configuration
         *
         * @return
         */
        void *custom () MANAPICORE_NOEXCEPT;

        /**
         * Get the current HTTP status code
         * @return the HTTP status code
         */
        MANAPICORE_NODISCARD uint16_t status_code () const MANAPICORE_NOEXCEPT;

        /**
         * Send the request to the server
         * @return OK if there's no error, otherwise it returns InvalidArgument, AlreadyExists
         */
        future<manapi::status> perform( manapi::cancel_token token = nullptr );

        /**
         * Calls async_doit() and returns the string result
         * @return the string result
         */
        future<manapi::status_or<std::string>> text();

        /**
         * Calls async_doit() and returns the JSON result
         * @return the JSON result
         */
        future<manapi::status_or<manapi::json>> json();

        /**
         * Get the headers from the response
         * @return
         */
        std::map <std::string, std::string, std::less<>> &headers();

        /**
         * clear current state
         */
        void clear ();
    private:
        std::unique_ptr <data_t> m_data;
    };
}

#endif