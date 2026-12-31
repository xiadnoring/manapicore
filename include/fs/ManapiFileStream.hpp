#pragma once

#include "../ManapiUtils.hpp"
#include "../ManapiEventLoop.hpp"
#include "../ManapiThreadPool.hpp"
#include "../std/ManapiCancelToken.hpp"

namespace manapi::io::fs {
    class fstream : public std::enable_shared_from_this<fstream> {
        fstream (std::string path, cancel_token cancellation);

        fstream (ev::unique_file path, cancel_token cancellation);

        fstream (ev::file path, bool own, cancel_token cancellation);
    public:
        struct fstream_data_t;

        enum seek_flag_t {
            FILE_SEEK_START = 0,
            FILE_SEEK_CURRENT
        };


        operator bool () const MANAPICORE_NOEXCEPT;

        static manapi::status_or<std::shared_ptr<fstream>> create (std::string path, cancel_token cancellation = nullptr) MANAPICORE_NOEXCEPT;

        static manapi::status_or<std::shared_ptr<fstream>> create (ev::unique_file fd, cancel_token cancellation = nullptr) MANAPICORE_NOEXCEPT;

        static manapi::status_or<std::shared_ptr<fstream>> create (ev::file fd, bool own, cancel_token cancellation = nullptr) MANAPICORE_NOEXCEPT;

        fstream (fstream &&n) MANAPICORE_NOEXCEPT = delete;

        fstream &operator=(fstream &&n) MANAPICORE_NOEXCEPT = delete;

        fstream (const fstream &n) = delete;

        fstream &operator=(const fstream &n) = delete;

        future<manapi::ev::status> open (int flags, int mode = 0644);

        MANAPICORE_NODISCARD bool is_open () const;

        ~fstream();

        future<ssize_t> read (void *buff, std::size_t buff_size);

        future<ssize_t> write (const void *buff, std::size_t buff_size);

        future<ssize_t> fwrite (const void *buff, std::size_t buff_size);

        future<ssize_t> fread (void *buff, std::size_t buff_size);

        future<ssize_t> read (manapi::slice_view slice);

        future<ssize_t> write (manapi::slice_view slice);

        future<ssize_t> fread (manapi::slice_view slice);

        future<ssize_t> fwrite (manapi::slice_view slice);

        void close ();

        MANAPICORE_NODISCARD int64_t tellg() const;

        int64_t seekg (int64_t pos, seek_flag_t flag = FILE_SEEK_START);

        MANAPICORE_NODISCARD manapi::future<manapi::ev::status_or<std::size_t>> size () const;

        MANAPICORE_NODISCARD bool eof () const;
    private:
        fstream_data_t* m_data;
    };
}
