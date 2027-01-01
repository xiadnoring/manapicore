#pragma once

#include <memory>
#include <functional>

#include <manapicore/ManapiErrors.hpp>
#include <manapicore/ManapiUtils.hpp>

namespace manapi {
    struct cancel_token_data_t;

    class cancel_token {
    public:
        cancel_token (std::nullptr_t);

        cancel_token ();

        static cancel_token unit (cancel_token cancellation);

        cancel_token sub () const;

        cancel_token (cancel_token &&n) MANAPICORE_NOEXCEPT;

        cancel_token &operator=(cancel_token &&n) MANAPICORE_NOEXCEPT;

        cancel_token (const cancel_token &n);

        cancel_token &operator=(const cancel_token &n);

        ~cancel_token();

        explicit operator bool () const;

        /**
         * Reset it
         *
         * @return self
         */
        cancel_token &operator=(std::nullptr_t);

        /**
         * Reuse of the cancellation object
         *
         * @param ctx Async runtime
         */
        void reset ();

        /**
         * Set a callback that will be called while canceling
         *
         * @param callback Callback that will be called while canceling
         * @note It must be called only in @code event loop thread@endcode
         */
        void cancel_callback (std::move_only_function<void()> callback) MANAPICORE_NOEXCEPT;

        /**
         * Set an other cancellation that will be cancelled while canceling
         *
         * @param cancellation Other cancellation
         * @note It must be called only in @code event loop thread@endcode
         */
        void cancel_callback (cancel_token cancellation);

        /**
         * Send a canellation signal
         *
         * @throw manapi::exception with error code @code ERR_CANCELLATION_FAILED@endcode in case of failure while sending a signal
         */
        void cancel () MANAPICORE_NOEXCEPT;

        /**
         * Request a callback to cancel your action
         */
        void ask_cancel_callback () MANAPICORE_NOEXCEPT;

        /**
         * Returns true if token was cancelled
         */
        MANAPICORE_NODISCARD bool is_cancelled () const MANAPICORE_NOEXCEPT;

        /**
         * Set timeout in milliseconds
         *
         * @param timeout Timeout in milliseconds
         * @return Ok on succes, otherwise it returns InternalError, ResourceExhausted
         */
        manapi::status timeout (size_t timeout) MANAPICORE_NOEXCEPT;

        /**
         * Set timeout in millseconds
         * @param timeout Timeout in millseconds
         * @return this
         */
        cancel_token &tm (size_t timeout);

        /**
         * It will return a message stating that it asks
         * a callback for cancellation
         *
         * @return a message stating that it asks a callback for cancellation
         */
        MANAPICORE_NODISCARD bool contains_cancel_callback () const;

        /**
         * Disable cancellation without calling the callback to cancel
         */
        void disable ();

        MANAPICORE_NODISCARD const std::shared_ptr<cancel_token_data_t> &data () const MANAPICORE_NOEXCEPT;
    private:
        std::shared_ptr<cancel_token_data_t> m_data;
    };
}
