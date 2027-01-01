/**
 * @file ManapiErrors.hpp
 * @brief Provides utilities to work with errors
 *
 * @author Timur Zajnullin
 */

#pragma once

#include <string>
#include <memory>
#include <format>
#include <optional>
#include <cstdarg>

#include <manapicore/ManapiUtils.hpp>

namespace manapi {
    /**
     * base status codes
     */
    enum errc {
        /**
         * Not an error;
         * returned on success.
         */
        ERR_OK = 0,
        /**
         * 	Unknown error. For example, this error may be returned when a Status
         * 	value received from another address space belongs to an error space
         * 	that is not known in this address space. Also errors raised by APIs
         * 	that do not return enough error information may be converted to this error.
         */
        ERR_UNKNOWN,
        /**
         * The client specified an invalid argument.
         * Note that this differs from FAILED_PRECONDITION.
         * INVALID_ARGUMENT indicates arguments that are problematic
         * regardless of the state of the system (e.g., a malformed file name).
         */
        ERR_INVALID_ARGUMENT,
        /**
         * Some requested entity (e.g., file or directory) was not found.
         * Note to server developers: if a request is denied for an entire class of users,
         * such as gradual feature rollout or undocumented allowlist,
         * NOT_FOUND may be used. If a request is denied for some users within
         * a class of users, such as user-based access control, PERMISSION_DENIED must be used.
         */
        ERR_NOT_FOUND,
        /**
         * The operation was cancelled, typically by the caller.
         */
        ERR_CANCELLED,
        /**
         * The deadline expired before the operation could complete.
         * For operations that change the state of the system,
         * this error may be returned even if the operation has completed successfully.
         * For example, a successful response from a server could
         * have been delayed long enough for the deadline to expire.
         */
        ERR_DEADLINE_EXCEEDED,
        /**
         * The entity that a client attempted to
         * create (e.g., file or directory) already exists.
         */
        ERR_ALREADY_EXISTS,
        /**
         * The caller does not have permission to execute the specified operation.
         * PERMISSION_DENIED must not be used for rejections caused by exhausting
         * some resource (use RESOURCE_EXHAUSTED instead for those errors).
         * PERMISSION_DENIED must not be used if the caller can not be
         * identified (use UNAUTHENTICATED instead for those errors).
         * This error code does not imply the request is valid or the
         * requested entity exists or satisfies other pre-conditions.
         */
        ERR_PERMISSION_DENIED,
        /**
         * The request does not have valid authentication credentials for the operation.
         */
        ERR_UNAUTHENTICATED,
        /**
         * Some resource has been exhausted, perhaps a per-user quota, or perhaps the entire file system is out of space.
         */
        ERR_RESOURCE_EXHAUSTED,
        /**
         * The operation was rejected because the system
         * is not in a state required for the operation’s execution.
         * For example, the directory to be deleted is non-empty,
         * an rmdir operation is applied to a non-directory, etc.
         */
        ERR_FAILED_PRECONDITION,
        /**
         * The operation was aborted, typically due to a concurrency
         * issue such as a sequencer check failure or transaction abort.
         * See the guidelines above for deciding
         * between FAILED_PRECONDITION, ABORTED, and UNAVAILABLE.
         */
        ERR_ABORTED,
        /**
         * The service is currently unavailable.
         * This is most likely a transient condition, which can be corrected
         * by retrying with a backoff.
         * Note that it is not always safe to retry non-idempotent operations.
         */
        ERR_UNAVAILABLE,
        /**
         * The operation was attempted past the valid range.
         */
        ERR_OUT_OF_RANGE,
        /**
         * The operation is not implemented or is not supported/enabled in this service.
         */
        ERR_UNIMPLEMENTED,
        /**
         * Internal errors.
         * This means that some invariants expected by the underlying
         * system have been broken.
         * This error code is reserved for serious errors.
         */
        ERR_INTERNAL,
        /**
         * Unrecoverable data loss or corruption.
         */
        ERR_DATA_LOSS
    };

    /**
     * Get an error message as a string
     *
     * @param errnum the error code
     * @return
     */
    std::string_view get_msg_by_err_num(errc errnum);

    /**
     * Extract data from the std::exception_ptr
     *
     * @param err exception pointer
     * @param errnum output error code
     * @param msg output error message
     */
    void extract_exception_ptr (std::exception_ptr err, int *errnum, std::string *msg);
    /**
     * Extract data from the std::exception_ptr
     *
     * @param err exception pointer
     * @param errnum output error code
     * @param msg output error message
     * @param msg_size output error message size
     */
    void extract_exception_ptr (std::exception_ptr err, int *errnum, char *msg, std::size_t *msg_size);

    union messages_storage {
        std::string_view m_view{};
        std::string m_str;

        ~messages_storage();
    };

    class messages {
    public:
        messages();

        ~messages();

        messages (messages &&n) MANAPICORE_NOEXCEPT;

        messages& operator= (messages &&n) MANAPICORE_NOEXCEPT;

        messages (const messages &n);

        messages& operator= (const messages &n);

        void errnum (manapi::errc code) MANAPICORE_NOEXCEPT;

        MANAPICORE_NODISCARD manapi::errc errnum () const MANAPICORE_NOEXCEPT;

        MANAPICORE_NODISCARD std::string_view msg_view () const MANAPICORE_NOEXCEPT;

        std::string msg () MANAPICORE_NOEXCEPT;

        void msg_view (std::string_view msg) MANAPICORE_NOEXCEPT;

        void msg (std::string msg) MANAPICORE_NOEXCEPT;
    private:
        messages_storage m_data;
        uint32_t m_errnum;
    };

    /**
     * manapi exception
     */
    /**
     * the message ownership policy for status/exception: by default the
     * message is COPIED, so passing e.what() or any temporary is always safe.
     * MSG_BORROW is for string literals only (zero allocations)
     */
    enum msg_policy {
        MSG_COPY = 0,
        MSG_BORROW = 1
    };

    class exception final : public std::exception {
    public:
        explicit exception (messages msg);
        /**
         * initialize exception
         * @param errnum error code
         * @param message error message
         */
        explicit exception (manapi::errc errnum, std::string message);

        /**
         * initialize exception
         * @param errnum error code
         * @param message error message. copied by default (MSG_COPY); pass
         *        MSG_BORROW only for the messages that outlive the
         *        exception (literals)
         */
        explicit exception (manapi::errc errnum, std::string_view message, msg_policy policy = MSG_COPY);

        /**
         * initialize exception
         * @param errnum error code
         * @param fmt error message. must contains a zero end
         * @param ... arguments
         */
        explicit exception (manapi::errc errnum, std::string_view fmt, ...);

        /**
         * initialize exception
         * @param errnum error code
         * @param message error message. copied by default (MSG_COPY); pass
         *        MSG_BORROW only for the messages that outlive the
         *        exception (literals)
         */
        explicit exception (manapi::errc errnum, const char *message, msg_policy policy = MSG_COPY);

        exception (const exception &n);

        exception &operator=(const exception &n);

        ~exception() override;

        MANAPICORE_NODISCARD const char * what() const MANAPICORE_NOEXCEPT override;

        /**
         * Get the error code
         *
         * @return the error code
         */
        MANAPICORE_NODISCARD manapi::errc errc () const;
    private:
        messages m_data;
    };

    class status {
    public:
        status ();

        virtual ~status ();

        status (messages msg);

        /**
         * @param msg the message. copied by default (MSG_COPY); pass
         *            MSG_BORROW only for the messages that outlive the
         *            status (literals)
         */
        status (errc code, const char *msg, msg_policy policy = MSG_COPY);

        /**
         * @param msg the message. copied by default (MSG_COPY); pass
         *            MSG_BORROW only for the messages that outlive the
         *            status (literals)
         */
        status (errc code, std::string_view msg, msg_policy policy = MSG_COPY);

        status (errc code, std::string_view msg, va_list args);

        status (errc code, std::string msg);

        status (status &&n) MANAPICORE_NOEXCEPT;

        status& operator= (status &&n) MANAPICORE_NOEXCEPT;

        status (const status &n);

        status& operator= (const status &n);

        /**
         * Get the error message from the status
         *
         * @return the error message
         */
        MANAPICORE_NODISCARD std::string_view msg () const;

        /**
         * Get the error code from the status
         *
         * @return the error code
         */
        MANAPICORE_NODISCARD errc code () const;

        /**
         * Is there no error
         *
         * @return true if there's no error
         */
        MANAPICORE_NODISCARD bool ok () const;

        /**
         * do log using the status
         */
        void log () const;

        /**
         * get the error code as a string
         *
         * @return the error code as a string
         */
        MANAPICORE_NODISCARD std::string_view status_msg () const;

        /**
         * If there is error it throws an exception
         *
         * @throws manapi::exception with the error code from the status
         */
        void unwrap () const;

        MANAPICORE_NODISCARD virtual std::string fullmsg () const;

        void stacktrace () const MANAPICORE_NOEXCEPT;

        MANAPICORE_NODISCARD operator bool () const MANAPICORE_NOEXCEPT;

        void data (messages data);

        messages data ();

        messages copy_data ();
    protected:
        messages m_data;
    };

    template<typename T, typename E = manapi::status>
    requires(!std::is_same_v<E, T>)
    class status_or {
    public:
        status_or (T &&value) : err_(), value_(std::forward<decltype(value)>(value)) {}

        status_or (E &&st) : err_(std::forward<decltype(st)>(st)) {}

        status_or (const T &value) : err_(), value_(value) {}

        status_or (const E &st) : err_(st) {}

        status_or(status_or &&n) MANAPICORE_NOEXCEPT = default;

        status_or&operator=(status_or &&n) MANAPICORE_NOEXCEPT = default;

        /**
         * get the error code from the status
         *
         * @return the error code from the status
         */
        MANAPICORE_NODISCARD manapi::errc code () const {
            return this->err_.code();
        }

        /**
         * get the error code as a string from the status
         *
         * @return the error code as a string
         */
        MANAPICORE_NODISCARD std::string_view status_msg () const {
            return this->err_.status_msg();
        }

        /**
         * get the error message from the status
         *
         * @return the error message
         */
        MANAPICORE_NODISCARD std::string_view message () const {
            return this->err_.msg();
        }

        /**
         * get the result if it exists
         *
         * @return the result if it exists, but otherwise, it throws
         * the exception
         * @throws manapi::exception with error code from the status
         */
        T &&unwrap () {
            this->err_.unwrap();
            return std::move(this->value_.value());
        }

        /**
         * is there no error
         *
         * @return true if there's no error, otherwise it returns false
         */
        MANAPICORE_NODISCARD bool ok () const MANAPICORE_NOEXCEPT {
            return this->err_.code() == manapi::ERR_OK;
        }

        /**
         * get the error status
         *
         * @return the error status
         */
        E &&err () MANAPICORE_NOEXCEPT {
            return std::move(this->err_);
        }

        MANAPICORE_NODISCARD operator bool () MANAPICORE_NOEXCEPT {
            return this->err_.ok();
        }
    protected:
        E err_;
        std::optional<T> value_;
    };

#define MANAPI__STATUS_GEN(label, code) \
    inline status status_ ## label () { return manapi::status (manapi::ERR_ ## code, #label); } \
    inline status status_ ## label (std::string_view msg) { return manapi::status (manapi::ERR_ ## code, msg); } \
    inline status status_ ## label (std::string &&msg) { return manapi::status (manapi::ERR_ ## code, std::forward<decltype(msg)> (msg)); } \
    inline status status_ ## label (const char *msg) { return manapi::status (manapi::ERR_ ## code, std::string_view (msg)); }             \
    inline status status_ ## label (std::string_view fmt, ...) { va_list args; va_start(args, fmt); return manapi::status (manapi::ERR_ ## code, fmt, args); va_end(args); }

    MANAPI__STATUS_GEN (ok, OK);
    MANAPI__STATUS_GEN (unknown, UNKNOWN);
    MANAPI__STATUS_GEN (cancelled, CANCELLED);
    MANAPI__STATUS_GEN (invalid_argument, INVALID_ARGUMENT);
    MANAPI__STATUS_GEN (deadline_exceeded, DEADLINE_EXCEEDED);
    MANAPI__STATUS_GEN (not_found, NOT_FOUND);
    MANAPI__STATUS_GEN (already_exists, ALREADY_EXISTS);
    MANAPI__STATUS_GEN (permission_denied, PERMISSION_DENIED);
    MANAPI__STATUS_GEN (resource_exhausted, RESOURCE_EXHAUSTED);
    MANAPI__STATUS_GEN (failed_precondition, FAILED_PRECONDITION);
    MANAPI__STATUS_GEN (aborted, ABORTED);
    MANAPI__STATUS_GEN (unavailable, UNAVAILABLE);
    MANAPI__STATUS_GEN (out_of_range, OUT_OF_RANGE);
    MANAPI__STATUS_GEN (unimplemented, UNIMPLEMENTED);
    MANAPI__STATUS_GEN (internal, INTERNAL);
    MANAPI__STATUS_GEN (data_loss, DATA_LOSS);

#undef MANAPI__STATUS_GEN

    template<typename T>
    auto unwrap (T &&status) {
       return status.unwrap();
    }

    manapi::status_or<std::string> vsprintf ( const char *data, va_list args ) MANAPICORE_NOEXCEPT;
}

template <>
struct std::formatter<manapi::errc> : std::formatter<int> {};