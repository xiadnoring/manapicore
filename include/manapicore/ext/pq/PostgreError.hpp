#pragma once

#include <manapicore/ManapiUtils.hpp>
#include <manapicore/rt/ManapiRuntime.hpp>
#include <manapicore/rt/ManapiSocket.hpp>

namespace manapi::ext::pq {
    enum sql_states {
	    // Class 00 - Successful Completion
        SQL_STATE_OK = 0,
	    // Class 01 - Warning
        SQL_STATE_WARNING = 79507,
        SQL_STATE_DYNAMIC_RESULT_SETS_RETURNED = 79519,
        /* TODO: sql states (warning and etc) */
	    // Class 02 - No Data (this is also a warning class per the SQL standard)
        SQL_STATE_NODATA = 159014,
        // Class 03 - SQL Statement Not Yet Complete
        SQL_STATE_NOT_YET_COMPLETE = 238521,
        // Class 08 - Connection Exception
        SQL_STATE_CONN_EXCEPTION = 636056,
        SQL_STATE_CONN_NOT_EXISTS = 636059,
        SQL_STATE_CONN_FAILURE = 636062,
        SQL_STATE_CONN_NON_ESTABLISHED = 636057,
        SQL_STATE_CONN_REJECTED = 636060,
        SQL_STATE_TRANS_RESOLUITON_UKNOWN = 636063,
        SQL_STATE_PROTOCOL_VIOLATION = 682282,
        // Class 23 - Integrity Constraint Violation
        SQL_STATE_INTEGRITY_CONSTRAINT_VIOLATION = 7076123,
        SQL_STATE_RESTRICT_VIOLATION = 7076124,
        SQL_STATE_NOT_NULL_VIOLATION = 7085370,
        SQL_STATE_FOREIGN_KEY_VIOLATION = 7085371,
        SQL_STATE_UNIQUE_VIOLATION = 7085373,
        SQL_STATE_CHECK_VIOLATION = 7085415,
        SQL_STATE_EXCLUSION_VIOLATION = 7122349,
        // Class 3D - Invalid Catalog Name
        SQL_STATE_INVALID_CATALOG_NAME = 11289994,
	    // Class 3F - Invalid Schema Name
        SQL_STATE_INVALID_SCHEMA_NAME = 11449008,
        // Class XX - Internal Error
        SQL_STATE_INTERNAL_ERROR = 115444164,
        SQL_STATE_DATA_CORRUPTED = 115444165,
        SQL_STATE_DATA_INDEX_CORRUPTED = 115444166
    };
    /**
     * error status for the OS event
     */
    class status final : public manapi::status {
    public:
        /**
         * initialize error status
         */
        status ();

        ~status () override;

        status (manapi::errc code, std::string_view msg);

        status (manapi::errc code, std::string_view msg, std::size_t sqlcode, std::string sqlmsg);

        status (manapi::errc code, std::string msg, std::size_t sqlcode, std::string sqlmsg);

        status (manapi::errc code, const char * msg, std::size_t sqlcode, std::string sqlmsg);

        status (status &&n) MANAPICORE_NOEXCEPT;

        status &operator=(status &&n) MANAPICORE_NOEXCEPT;

        status (manapi::status &&n) MANAPICORE_NOEXCEPT;

        status &operator=(manapi::status &&n) MANAPICORE_NOEXCEPT;

        status (const status &n);

        MANAPICORE_NODISCARD std::string fullmsg() const override;

        MANAPICORE_NODISCARD bool is_sqlerr () const MANAPICORE_NOEXCEPT;

        /**
         * Get the sql error msg
         * @return sql error msg
         */
        MANAPICORE_NODISCARD std::string_view sqlmsg () const MANAPICORE_NOEXCEPT;

        /**
         * Get the sql status code
         * @return sql status code
         */
        MANAPICORE_NODISCARD sql_states sqlcode () const MANAPICORE_NOEXCEPT;

    private:
        std::size_t m_sqlcode;
        std::string m_sqlmsg;
    };

    template<typename T, typename E = manapi::ext::pq::status>
    class status_or final : public manapi::status_or<T, E> {
    public:
        /**
         * Initialize the status_or() instence
         * @param n the status error
         */
        status_or (ext::pq::status n) : manapi::status_or<T, E>(std::move(n)) {}

        status_or (T &&n) : manapi::status_or<T, E>(std::forward<decltype(n)>(n)) {}

        status_or (const T &n) : manapi::status_or<T, E>(n) {}

        status_or(status_or &&n) MANAPICORE_NOEXCEPT = default;

        status_or&operator=(status_or &&n) MANAPICORE_NOEXCEPT = default;

        /**
         * Get the sql error message
         * @return sql error message
         */
        MANAPICORE_NODISCARD std::string_view sqlmsg () const MANAPICORE_NOEXCEPT {
            return this->err_.sqlmsg();
        }

        MANAPICORE_NODISCARD int sqlcode () const MANAPICORE_NOEXCEPT {
            return this->err_.sqlcode();
        }

        MANAPICORE_NODISCARD bool is_sqlerr () const MANAPICORE_NOEXCEPT {
            return this->err_.is_sqlerr();
        }
    };
}