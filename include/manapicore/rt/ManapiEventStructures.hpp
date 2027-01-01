#pragma once

#include <type_traits>
#include <memory>

#include <manapicore/ext/uv.h>
#include <manapicore/ManapiUtils.hpp>
#include <manapicore/ManapiErrors.hpp>
#include <manapicore/log/ManapiDebug.hpp>

#define MANAPHTTP_UV_SINCE_AT(major,minor,patch) MANAPICORE_SINCE_AT_CUSTOM(UV_VERSION_MAJOR, UV_VERSION_MINOR, UV_VERSION_PATCH,major,minor,patch)
#define MANAPICORE_EV_CAST_STREAM(x) reinterpret_cast<uv_stream_t *> (x)
#define MANAPICORE_EV_CAST_HANDLE(x) reinterpret_cast <uv_handle_t *> (x)
#define MANAPICORE_EV_DEFAULT_PRIVATE_VAR(name_class, name_struct)
#define MANAPICORE_EV_DEFAULT(name_class, name_struct) \
        void unbind (uv_close_cb cb) MANAPICORE_NOEXCEPT;\
        void unbind () MANAPICORE_NOEXCEPT;\
        void data (void *data) MANAPICORE_NOEXCEPT;\
        void *data () MANAPICORE_NOEXCEPT; \
        loop_ref loop () MANAPICORE_NOEXCEPT; \
        name_struct* custom () MANAPICORE_NOEXCEPT; \
        bool is_active () MANAPICORE_NOEXCEPT; \
        void ref () MANAPICORE_NOEXCEPT; \
        void unref () MANAPICORE_NOEXCEPT; \
        ~name_class ();
#define MANAPICORE_EV_STREAM(name_class, name_struct) \
        int listen (int tcp_backlog, uv_connection_cb cb) MANAPICORE_NOEXCEPT; \
        static int ip4_addr (const char *ip, int port, sockaddr_in *addr) MANAPICORE_NOEXCEPT; \
        static int ip6_addr (const char *ip, int port, sockaddr_in6 *addr) MANAPICORE_NOEXCEPT;
#define MANAPICORE_EV_CHECK(expr) if (expr) { throw manapi::exception (manapi::ERR_INTERNAL, #expr); }

namespace manapi {
    /**
     * Cross platform representation of a fd object
     */
    typedef uv_os_fd_t fd_t;
    /**
     * Cross platform representation of a socket object
     */
    typedef uv_os_sock_t socket_t;
}

namespace manapi::ev {
    /**
     * Cross platform representation of a buffer object
     */
    typedef uv_buf_t buff_t;
    /**
     *Cross platform representation of a stream object
     */
    typedef uv_stream_t stream_t;

    enum pf_ip_types {
        /* equals PF_INET */
        IPv4 = PF_INET,
        /* equals PF_INET6 */
        IPv6 = PF_INET6
    };

    enum udp_flags {
        UDP_IPV6ONLY = UV_UDP_IPV6ONLY,
        UDP_REUSEADDR = UV_UDP_REUSEADDR,
#if MANAPHTTP_UV_SINCE_AT(1, 49, 0)
        UDP_REUSEPORT = UV_UDP_REUSEPORT,
#else
        UDP_REUSEPORT = 0,
#endif
        UDP_MMSG_CHUNK = UV_UDP_MMSG_CHUNK,
        UDP_MMSG_FREE = UV_UDP_MMSG_FREE,
        UDP_PARTIAL = UV_UDP_PARTIAL,
        UDP_LINUX_RECVERR = UV_UDP_LINUX_RECVERR,
        UDP_RECVMMSG = UV_UDP_RECVMMSG
    };

    enum tcp_flags {
        TCP_IPV6ONLY = UV_TCP_IPV6ONLY,
#if MANAPHTTP_UV_SINCE_AT(1,49,0)
        TCP_REUSEPORT = UV_TCP_REUSEPORT,
#else
        TCP_REUSEPORT = 0,
#endif
    };

    enum run_modes {
        RUN_DEFAULT = UV_RUN_DEFAULT,
        RUN_ONCE = UV_RUN_ONCE,
        RUN_NOWAIT = UV_RUN_NOWAIT
    };

    enum dirents {
        DIRENT_UNKNOWN = UV_DIRENT_UNKNOWN,
        DIRENT_FILE = UV_DIRENT_FILE,
        DIRENT_DIR = UV_DIRENT_DIR,
        DIRENT_LINK = UV_DIRENT_LINK,
        DIRENT_FIFO = UV_DIRENT_FIFO,
        DIRENT_SOCKET = UV_DIRENT_SOCKET,
        DIRENT_CHAR = UV_DIRENT_CHAR,
        DIRENT_BLOCK = UV_DIRENT_BLOCK
    };

    enum types {
        EV_TIMER = 0,
        EV_WRITE,
        EV_IO,
        EV_TCP,
        EV_UDP,
        EV_PREPARE,
        EV_CHECK,
        EV_IDLE,
        EV_ASYNC
    };

    enum flags {
        READ = 1<<0,
        WRITE = 1<<1,
        DISCONNECT = 1<<2,
        PRIORITIZED = 1<<3
    };

    static_assert((int)flags::READ == (int)UV_READABLE && (int)flags::WRITE == (int)UV_WRITABLE
        && (int)flags::DISCONNECT == (int)UV_DISCONNECT && (int)flags::PRIORITIZED == (int)UV_PRIORITIZED);
    enum fs_o_flags {
        FS_O_APPEND = UV_FS_O_APPEND,
        FS_O_CREAT = UV_FS_O_CREAT,
        FS_O_DIRECT = UV_FS_O_DIRECT,
        FS_O_DIRECTORY = UV_FS_O_DIRECTORY,
        FS_O_DSYNC = UV_FS_O_DSYNC,
        FS_O_EXCL = UV_FS_O_EXCL,
        FS_O_EXLOCK = UV_FS_O_EXLOCK,
        FS_O_FILEMAP = UV_FS_O_FILEMAP,
        FS_O_NOATIME = UV_FS_O_NOATIME,
        FS_O_NOCTTY = UV_FS_O_NOCTTY,
        FS_O_NOFOLLOW = UV_FS_O_NOFOLLOW,
        FS_O_NONBLOCK = UV_FS_O_NONBLOCK,
        FS_O_RANDOM = UV_FS_O_RANDOM,
        FS_O_RDONLY = UV_FS_O_RDONLY,
        FS_O_RDWR = UV_FS_O_RDWR,
        FS_O_SEQUENTIAL = UV_FS_O_SEQUENTIAL,
        FS_O_SHORT_LIVED = UV_FS_O_SHORT_LIVED,
        FS_O_SYMLINK = UV_FS_O_SYMLINK,
        FS_O_SYNC = UV_FS_O_SYNC,
        FS_O_TEMPORARY = UV_FS_O_TEMPORARY,
        FS_O_TRUNC = UV_FS_O_TRUNC,
        FS_O_WRONLY = UV_FS_O_WRONLY
    };

#if defined(_WIN32)
    enum fs_o_modes {
        /* read by owner */
        IRUSR = S_IREAD,
        /* write by owner */
        IWUSR = S_IWRITE,
        /* execute by owner */
        IXUSR = S_IEXEC,
        /* read, write, execute by owner */
        IRWXU = S_IREAD|S_IWRITE|S_IEXEC,

        /* read by owner */
        IRGRP = S_IREAD,
        /* write by owner */
        IWGRP = S_IWRITE,
        /* execute by owner  */
        IXGRP = S_IEXEC,
        /* read, write, execute by owner */
        IRWXG = S_IREAD|S_IWRITE|S_IEXEC,

        /* read by owner */
        IROTH = S_IREAD,
        /* write by owner */
        IWOTH = S_IWRITE,
        /* execute by owner */
        IXOTH = S_IEXEC,
        /* read, write, execute by owner */
        IRWXO = S_IREAD|S_IWRITE|S_IEXEC,

        /* regular file */
        IFREG = S_IFREG,
        /* socket */
        IFSOCK = 0,
        /* symbolic link */
        IFLNK = 0,
        /* block device */
        IFBLK = 0,
        /* directory */
        IFDIR = S_IFDIR,
        /* character device */
        IFCHR = S_IFCHR,
        /* FIFO */
        IFIFO = 0,
        /* bit mask for the file type bit field */
        IFMT = S_IFMT
    };
#else
    enum fs_o_stat {
        /* read by owner */
        IRUSR = S_IRUSR,
        /* write by owner */
        IWUSR = S_IWUSR,
        /* execute by owner */
        IXUSR = S_IXUSR,
        /* read, write, execute by owner */
        IRWXU = S_IRWXU,

        /* read by group */
        IRGRP = S_IRGRP,
        /* write by group */
        IWGRP = S_IWGRP,
        /* execute by group  */
        IXGRP = S_IXGRP,
        /* read, write, execute by group */
        IRWXG = S_IRWXG,

        /* read by others */
        IROTH = S_IROTH,
        /* write by others */
        IWOTH = S_IWOTH,
        /* execute by others */
        IXOTH = S_IXOTH,
        /* read, write, execute by others */
        IRWXO = S_IRWXO,

        /* regular file */
        IFREG = S_IFREG,
        /* socket */
        IFSOCK = S_IFSOCK,
        /* symbolic link */
        IFLNK = S_IFLNK,
        /* block device */
        IFBLK = S_IFBLK,
        /* directory */
        IFDIR = S_IFDIR,
        /* character device */
        IFCHR = S_IFCHR,
        /* FIFO */
        IFIFO = S_IFIFO,
        /* bit mask for the file type bit field */
        IFMT = S_IFMT
    };
#endif

    enum sys_errors {

        /* operation not permitted (-1) */
        ERR_PERM = UV_EPERM ,
        /* no such file or directory (-2) */
        ERR_NOENT = UV_ENOENT ,
        /* no such process (-3) */
        ERR_SRCH = UV_ESRCH ,
        /* interrupted system call (-4) */
        ERR_INTR = UV_EINTR ,
        /* i/o error (-5) */
        ERR_IO = UV_EIO ,
        /* no such device or address (-6) */
        ERR_NXIO = UV_ENXIO ,
        /* argument list too long (-7) */
        ERR_2BIG = UV_E2BIG,
        /* bad file descriptor (-9) */
        ERR_BADF = UV_EBADF ,
        /* resource temporarily unavailable (-11) */
        ERR_AGAIN = UV_EAGAIN ,
        /* not enough memory (-12) */
        ERR_NOMEM = UV_ENOMEM ,
        /* permission denied (-13) */
        ERR_ACCES = UV_EACCES,
        /* bad address in system call argument (-14) */
        ERR_FAULT = UV_EFAULT ,
        /* resource busy or locked (-16) */
        ERR_BUSY = UV_EBUSY ,
        /* file already exists (-17) */
        ERR_EXIST = UV_EEXIST ,
        /* cross-device link not permitted (-18) */
        ERR_XDEV = UV_EXDEV ,
        /* no such device (-19) */
        ERR_NODEV = UV_ENODEV ,
        /* not a directory (-20) */
        ERR_NOTDIR = UV_ENOTDIR ,
        /* illegal operation on a directory (-21) */
        ERR_ISDIR = UV_EISDIR ,
        /* invalid argument (-22) */
        ERR_INVAL = UV_EINVAL ,
        /* file table overflow (-23) */
        ERR_NFILE = UV_ENFILE ,
        /* too many open files (-24) */
        ERR_MFILE = UV_EMFILE ,
        /* inappropriate ioctl for device (-25) */
        ERR_NOTTY = UV_ENOTTY ,
        /* text file is busy (-26) */
        ERR_TXTBSY = UV_ETXTBSY ,
        /* file too large (-27) */
        ERR_FBIG = UV_EFBIG ,
        /* no space left on device (-28) */
        ERR_NOSPC = UV_ENOSPC ,
        /* invalid seek (-29) */
        ERR_SPIPE = UV_ESPIPE ,
        /* read-only file system (-30) */
        ERR_ROFS = UV_EROFS ,
        /* too many links (-31) */
        ERR_MLINK = UV_EMLINK ,
        /* broken pipe (-32) */
        ERR_PIPE = UV_EPIPE ,
        /* result too large (-34 ) */
        ERR_RANGE = UV_ERANGE ,
        /* name too long (-36) */
        ERR_NAMETOOLONG = UV_ENAMETOOLONG ,
        /* function not implemented (-38) */
        ERR_NOSYS = UV_ENOSYS ,
        /* directory not empty (-39) */
        ERR_NOTEMPTY = UV_ENOTEMPTY ,
        /* too many symbolic links encountered (-40) */
        ERR_LOOP = UV_ELOOP ,
#if MANAPHTTP_UV_SINCE_AT(1,45,0)
        /* protocol driver not attached (-49) */
        ERR_UNATCH = UV_EUNATCH,
        /* (-61) */
        ERR_NODATA = UV_ENODATA ,
#else
        ERR_UNATCH = UV_ERRNO_MAX,
        ERR_NODATA = UV_ERRNO_MAX ,
#endif
        /* machine is not on the network (-64) */
        ERR_NONET = UV_ENONET ,
        /* protocol error (-71) */
        ERR_PROTO = UV_EPROTO ,
        /* value too large for defined data type (-75) */
        ERR_OVERFLOW = UV_EOVERFLOW ,
        /* illegal byte sequence (-84) */
        ERR_ILSEQ = UV_EILSEQ ,
        /* socket operation on non-socket (-88) */
        ERR_NOTSOCK = UV_ENOTSOCK ,
        /* destination address required (-89) */
        ERR_DESTADDRREQ = UV_EDESTADDRREQ ,
        /* message too long (-90) */
        ERR_MSGSIZE = UV_EMSGSIZE ,
        /* protocol wrong type for socket (-91) */
        ERR_PROTOTYPE = UV_EPROTOTYPE ,
        /* protocol not available (-92) */
        ERR_NOPROTOOPT = UV_ENOPROTOOPT ,
        /* protocol not supported (-93) */
        ERR_PROTONOSUPPORT = UV_EPROTONOSUPPORT ,
        /* socket type not supported (-94) */
        ERR_SOCKTNOSUPPORT = UV_ESOCKTNOSUPPORT ,
        /* operation not supported on socket (-95) */
        ERR_NOTSUP = UV_ENOTSUP ,
        /* address family not supported (-97) */
        ERR_AFNOSUPPORT = UV_EAFNOSUPPORT,
        /* address already in use (-98)*/
        ERR_ADDRINUSE = UV_EADDRINUSE,
        /* address not available (-99) */
        ERR_ADDRNOTAVAIL = UV_EADDRNOTAVAIL,
        /* network is down (-100) */
        ERR_NETDOWN = UV_ENETDOWN ,
        /* network is unreachable (-101) */
        ERR_NETUNREACH = UV_ENETUNREACH ,
        /* software caused connection abort (-103) */
        ERR_CONNABORTED = UV_ECONNABORTED ,
        /* connection reset by peer (-104) */
        ERR_CONNRESET = UV_ECONNRESET ,
        /* no buffer space available (-105) */
        ERR_NOBUFS = UV_ENOBUFS ,
        /* socket is already connected (-106) */
        ERR_ISCONN = UV_EISCONN ,
        /* socket is not connected (-107) */
        ERR_NOTCONN = UV_ENOTCONN ,
        /* cannot send after transport endpoint shutdown (-108) */
        ERR_SHUTDOWN = UV_ESHUTDOWN ,
        /* connection timed out (-110) */
        ERR_TIMEDOUT = UV_ETIMEDOUT ,
        /* connection refused (-111) */
        ERR_CONNREFUSED = UV_ECONNREFUSED ,
        /* (-112) */
        ERR_HOSTDOWN = UV_EHOSTDOWN ,
        /* host is unreachable (-113) */
        ERR_HOSTUNREACH = UV_EHOSTUNREACH ,
        /* connection already in progress (-114) */
        ERR_ALREADY = UV_EALREADY ,
        /* (-121) */
        ERR_REMOTEIO = UV_EREMOTEIO ,
        /* operation canceled (-125) */
        ERR_CANCELED = UV_ECANCELED ,
        /* address family not supported (-3000) */
        ERR_AI_ADDRFAMILY = UV_EAI_ADDRFAMILY ,
        /* temporary failure (-3001) */
        ERR_AI_AGAIN = UV_EAI_AGAIN ,
        /* bad ai_flags value (-3002) */
        ERR_AI_BADFLAGS = UV_EAI_BADFLAGS ,
        /* request canceled (-3003) */
        ERR_AI_CANCELED = UV_EAI_CANCELED ,
        /* permanent failure (-3004) */
        ERR_AI_FAIL = UV_EAI_FAIL ,
        /* ai_family not supported (-3005) */
        ERR_AI_FAMILY = UV_EAI_FAMILY ,
        /* out of memory (-3006) */
        ERR_AI_MEMORY = UV_EAI_MEMORY ,
        /* no address (-3007) */
        ERR_AI_NODATA = UV_EAI_NODATA ,
        /* unknown node or service (-3008) */
        ERR_AI_NONAME = UV_EAI_NONAME ,
        /* argument buffer overflow (-3009) */
        ERR_AI_OVERFLOW = UV_EAI_OVERFLOW ,
        /* service not available for socket type (-3010) */
        ERR_AI_SERVICE = UV_EAI_SERVICE ,
        /* socket type not supported (-3011) */
        ERR_AI_SOCKTYPE = UV_EAI_SOCKTYPE ,
        /* invalid value for hints (-3013) */
        ERR_AI_BADHINTS = UV_EAI_BADHINTS ,
        /* resolved protocol is unknown (-3014) */
        ERR_AI_PROTOCOL = UV_EAI_PROTOCOL ,
        /* inappropriate file type or format (-4028) */
        ERR_FTYPE = UV_EFTYPE ,
        /* invalid Unicode character (-4080) */
        ERR_CHARSET = UV_ECHARSET ,
        /* unknown error (-4094) */
        ERR_UNKNOWN = UV_UNKNOWN ,
        /* end of file (-4095) */
        ERR_EOF = UV_EOF ,
        /* exec format error (since libuv 1.45; NOT defined on Windows) */
#if defined(UV_ENOEXEC)
        ERR_ENOEXEC = UV_ENOEXEC,
#endif
        /* (-4096) */
        ERR_ERRNO_MAX = UV_ERRNO_MAX
    };

    /**
     * uv_handle_type mirror
     */
    enum handle_types {
        HANDLE_UNKNOWN = UV_UNKNOWN_HANDLE,
#define MANAPI_EV_HANDLE_XX(uc, lc) HANDLE_##uc = UV_##uc,
        UV_HANDLE_TYPE_MAP(MANAPI_EV_HANDLE_XX)
#undef MANAPI_EV_HANDLE_XX
        HANDLE_FILE = UV_FILE,
        HANDLE_TYPE_MAX = UV_HANDLE_TYPE_MAX
    };

    /**
     * uv_req_type mirror
     */
    enum req_types {
        REQ_UNKNOWN = UV_UNKNOWN_REQ,
#define MANAPI_EV_REQ_XX(uc, lc) REQ_##uc = UV_##uc,
        UV_REQ_TYPE_MAP(MANAPI_EV_REQ_XX)
#undef MANAPI_EV_REQ_XX
        REQ_TYPE_MAX = UV_REQ_TYPE_MAX
    };

    /**
     * uv_membership mirror
     */
    enum membership {
        MEMBERSHIP_LEAVE_GROUP = UV_LEAVE_GROUP,
        MEMBERSHIP_JOIN_GROUP = UV_JOIN_GROUP
    };

    /**
     * uv_fs_type mirror
     */
    enum fs_types {
        FS_UNKNOWN = UV_FS_UNKNOWN,
        FS_CUSTOM = UV_FS_CUSTOM,
        FS_OPEN = UV_FS_OPEN,
        FS_CLOSE = UV_FS_CLOSE,
        FS_READ = UV_FS_READ,
        FS_WRITE = UV_FS_WRITE,
        FS_SENDFILE = UV_FS_SENDFILE,
        FS_STAT = UV_FS_STAT,
        FS_LSTAT = UV_FS_LSTAT,
        FS_FSTAT = UV_FS_FSTAT,
        FS_FTRUNCATE = UV_FS_FTRUNCATE,
        FS_UTIME = UV_FS_UTIME,
        FS_FUTIME = UV_FS_FUTIME,
        FS_ACCESS = UV_FS_ACCESS,
        FS_CHMOD = UV_FS_CHMOD,
        FS_FCHMOD = UV_FS_FCHMOD,
        FS_FSYNC = UV_FS_FSYNC,
        FS_FDATASYNC = UV_FS_FDATASYNC,
        FS_UNLINK = UV_FS_UNLINK,
        FS_RMDIR = UV_FS_RMDIR,
        FS_MKDIR = UV_FS_MKDIR,
        FS_MKDTEMP = UV_FS_MKDTEMP,
        FS_RENAME = UV_FS_RENAME,
        FS_SCANDIR = UV_FS_SCANDIR,
        FS_LINK = UV_FS_LINK,
        FS_SYMLINK = UV_FS_SYMLINK,
        FS_READLINK = UV_FS_READLINK,
        FS_CHOWN = UV_FS_CHOWN,
        FS_FCHOWN = UV_FS_FCHOWN,
        FS_REALPATH = UV_FS_REALPATH,
        FS_COPYFILE = UV_FS_COPYFILE,
        FS_LCHOWN = UV_FS_LCHOWN,
        FS_OPENDIR = UV_FS_OPENDIR,
        FS_READDIR = UV_FS_READDIR,
        FS_CLOSEDIR = UV_FS_CLOSEDIR,
        FS_STATFS = UV_FS_STATFS,
        FS_MKSTEMP = UV_FS_MKSTEMP,
        FS_LUTIME = UV_FS_LUTIME
    };

    /**
     * uv_tty_mode_t mirror
     */
    enum tty_modes {
        TTY_MODE_NORMAL = UV_TTY_MODE_NORMAL,
        TTY_MODE_RAW = UV_TTY_MODE_RAW,
        TTY_MODE_IO = UV_TTY_MODE_IO
#if defined(UV_TTY_MODE_RAW_VT)
        , TTY_MODE_RAW_VT = UV_TTY_MODE_RAW_VT
#endif
    };

    struct buffer_deleter {
        void operator()(ev::buff_t *data);
    };

    struct chars_deleter {
        void operator()(const char *data);
    };

    template<typename T>
    struct impl_array_deleter {
        void operator () (const T *data) {
            delete[] data;
        }
    };

    /**
     * Data type used for streaming directory iteration.
     * Used by fs::opendir(), fs::readdir(), and fs::closedir().
     * dirents represents a user provided array of uv_dirent_t`s used to hold results.
     * `nentries is the user provided maximum array size of dirents.
     */
    typedef uv_dir_t dir_t;

    /* Cross platform representation of a file handle. */
    typedef uv_file file;

    /* Loop data reference */
    typedef uv_loop_t *loop_ref;

    typedef uv_handle_t handle;

    typedef uv_uid_t uid_t;

    typedef uv_gid_t gid_t;

    /* Cross platform (reduced) equivalent of struct dirent. Used in fs::scandir_next(). */
    typedef uv_dirent_t dirent_t;

    /* Reduced cross platform equivalent of struct statfs. Used in fs::statfs(). */
    typedef uv_statfs_t statfs_t;

    /* Stores the result of fs::stat() and other stat requests. */
    typedef uv_stat_t stat_t;

    struct dirent_deleter_t {
        void operator ()(manapi::ev::dirent_t *ptr) MANAPICORE_NOEXCEPT;
    };

    class unique_file {
    public:
        unique_file ();

        unique_file (ev::file fd);

        ~unique_file();

        unique_file (unique_file &&n) MANAPICORE_NOEXCEPT;

        unique_file (const unique_file &n) = delete;

        unique_file &operator= (unique_file &&n) MANAPICORE_NOEXCEPT;

        unique_file &operator= (const unique_file &n) = delete;

        manapi::status_or<ev::file> release () MANAPICORE_NOEXCEPT;

        MANAPICORE_NODISCARD ev::file get () const;

        void reset () MANAPICORE_NOEXCEPT;

        void reset (ev::file fd) MANAPICORE_NOEXCEPT;

        MANAPICORE_NODISCARD bool has_value () const MANAPICORE_NOEXCEPT;
    private:
        std::optional<ev::file> m_fd;
    };

    struct dir_deleter_t {
        void operator ()(ev::dir_t *ptr) MANAPICORE_NOEXCEPT;
    };

    class async {
        MANAPICORE_EV_DEFAULT_PRIVATE_VAR(async, uv_async_t)
    public:
        MANAPICORE_EV_DEFAULT(async, uv_async_t)

        /**
         * initialize the async watcher
         */
        async ();

        /**
         * bind the watcher
         * @param loop the loop reference
         * @return the status code
         */
        int bind (loop_ref loop) MANAPICORE_NOEXCEPT;

        /**
         * bind the watcher
         * @param loop the loop reference
         * @param cb the callback
         * @return the status code
         */
        int bind (loop_ref loop, uv_async_cb cb) MANAPICORE_NOEXCEPT;

        /**
         * send a request
         * @return the status code
         */
        int send () MANAPICORE_NOEXCEPT;

        /**
         * set the event loop callback
         * @return the status code
         */
        int set () MANAPICORE_NOEXCEPT;

        /**
         * set the custom callback
         * @param cb the custom callback
         * @return the status code
         */
        int set (uv_async_cb cb) MANAPICORE_NOEXCEPT;
    private:

        uv_async_t m_s;
    };

    class idle {
        MANAPICORE_EV_DEFAULT_PRIVATE_VAR(idle, uv_idle_t)
    public:
        MANAPICORE_EV_DEFAULT(idle, uv_idle_t)

        /**
         * initialize the idle watcher
         */
        idle ();

        /**
         * bind the watcher
         * @param loop the loop reference
         * @return the status code
         */
        int bind (loop_ref loop) MANAPICORE_NOEXCEPT;

        /**
         * start listening to the watcher with the event loop callback
         * @return the status code
         */
        int start () MANAPICORE_NOEXCEPT;

        /**
         * start listening to the watcher with the custom callback
         * @param cb the custom callback
         * @return the status code
         */
        int start (uv_idle_cb cb) MANAPICORE_NOEXCEPT;

        /**
         * stop listening to the watcher
         * @return the status code
         */
        int stop () MANAPICORE_NOEXCEPT;
    private:
        uv_idle_t m_s;
    };

    class check {
        MANAPICORE_EV_DEFAULT_PRIVATE_VAR(check, uv_check_t)
    public:
        MANAPICORE_EV_DEFAULT(check, uv_check_t)

        /**
         * initalize the watcher
         */
        check ();

        /**
         * bind the watcher
         * @param loop the loop reference
         * @return the status code
         */
        int bind (loop_ref loop) MANAPICORE_NOEXCEPT;

        /**
         * start listening to the watcher with the event loop callback
         * @return the status code
         */
        int start () MANAPICORE_NOEXCEPT;

        /**
         * start listening to the watcher with the custom callback
         * @param cb the custom callback
         * @return the status code
         */
        int start (uv_check_cb cb) MANAPICORE_NOEXCEPT;

        /**
         * stop listening to the watcher
         * @return the status code
         */
        int stop () MANAPICORE_NOEXCEPT;
    private:
        uv_check_t m_s;
    };

    class io {
        MANAPICORE_EV_DEFAULT_PRIVATE_VAR(io, uv_poll_t)
    public:
        MANAPICORE_EV_DEFAULT(io, uv_poll_t)

        io ();

        int bind (loop_ref loop, manapi::socket_t fd) {
            return (uv_poll_init_socket(loop, &this->m_s, fd));
        }

        template<typename T1 = manapi::fd_t>
        requires(std::is_same_v<int, manapi::socket_t>)
        int bind (loop_ref loop, int fd) {
            return uv_poll_init(loop, &this->m_s, fd);
        }

        int start (int revents, uv_poll_cb cb) MANAPICORE_NOEXCEPT;

        int start (int revents) MANAPICORE_NOEXCEPT;

        int start () MANAPICORE_NOEXCEPT;

        int restart (int revents) MANAPICORE_NOEXCEPT;

        int stop () MANAPICORE_NOEXCEPT;

        int events () MANAPICORE_NOEXCEPT;
    private:
        uv_poll_t m_s;
    };

    class write {
        MANAPICORE_EV_DEFAULT_PRIVATE_VAR(write, uv_write_t)
    public:
        MANAPICORE_EV_DEFAULT(write, uv_write_t)

        write ();

        int bind (uv_stream_t *stream, const uv_buf_t *buf, uint32_t nbufs, uv_write_cb cb) MANAPICORE_NOEXCEPT;

        int bind (uv_stream_t *stream, const uv_buf_t *buf, uint32_t nbufs) MANAPICORE_NOEXCEPT;
    private:
        uv_write_t m_s{};
    };

    class connect {
        MANAPICORE_EV_DEFAULT_PRIVATE_VAR(write, uv_write_t)
    public:
        MANAPICORE_EV_DEFAULT(connect, uv_connect_t)

        connect ();

        int bind (uv_tcp_t *p, const struct sockaddr *addr, uv_connect_cb cb) MANAPICORE_NOEXCEPT;

        int cancel () MANAPICORE_NOEXCEPT;
    private:
        uv_connect_t m_s{};
    };

    class tcp {
        MANAPICORE_EV_DEFAULT_PRIVATE_VAR(tcp, uv_tcp_t)
    public:
        MANAPICORE_EV_DEFAULT(tcp, uv_tcp_t)
        MANAPICORE_EV_STREAM(tcp, uv_tcp_t)

        tcp ();

        int listen (int tcp_backlog) MANAPICORE_NOEXCEPT;

        int bind (loop_ref loop) MANAPICORE_NOEXCEPT;

        int connect (uv_connect_t *connect, const struct sockaddr *addr, uv_connect_cb cb) MANAPICORE_NOEXCEPT;

        int accept (tcp *parent) MANAPICORE_NOEXCEPT;

        int read_start () MANAPICORE_NOEXCEPT;

        int read_start (uv_alloc_cb alloc, uv_read_cb cb) MANAPICORE_NOEXCEPT;

        int read_stop () MANAPICORE_NOEXCEPT;

        ssize_t try_write (const void *buff, std::size_t len) MANAPICORE_NOEXCEPT;

        ssize_t try_write (const ev::buff_t *buff, uint32_t nbuff) MANAPICORE_NOEXCEPT;

        int s_bind (const sockaddr *addr, uint32_t flags) MANAPICORE_NOEXCEPT;

        int getpeername (sockaddr *name, int *namelen) MANAPICORE_NOEXCEPT;

        int getsockname (sockaddr *name, int *namelen) MANAPICORE_NOEXCEPT;

        int close_reset (uv_close_cb close_cb) MANAPICORE_NOEXCEPT;

        int close_reset () MANAPICORE_NOEXCEPT;

        int keepalive (int enable, unsigned int delay) MANAPICORE_NOEXCEPT;

        int nodelay (int enable) MANAPICORE_NOEXCEPT;

        int simultaneous_accepts (int enable) MANAPICORE_NOEXCEPT;
    private:
        uv_tcp_t m_s;
    };

    class udp {
        MANAPICORE_EV_DEFAULT_PRIVATE_VAR(udp, uv_udp_t)
    public:
        MANAPICORE_EV_DEFAULT(udp, uv_udp_t)
        MANAPICORE_EV_STREAM(udp, uv_udp_t)

        udp ();

        int bind (loop_ref loop) MANAPICORE_NOEXCEPT;

        int s_bind (const sockaddr *addr, uint32_t flags) MANAPICORE_NOEXCEPT;

        int recv_start () MANAPICORE_NOEXCEPT;
        int recv_start (uv_alloc_cb alloc, uv_udp_recv_cb cb) MANAPICORE_NOEXCEPT;

        int recv_stop () MANAPICORE_NOEXCEPT;

        int connect (const struct sockaddr *addr) MANAPICORE_NOEXCEPT;

        int try_send (const uv_buf_t *buf, uint32_t nbuf, sockaddr *addr) MANAPICORE_NOEXCEPT;
    private:
        uv_udp_t m_s;
    };

    class udp_send {
        MANAPICORE_EV_DEFAULT_PRIVATE_VAR(udp_send, uv_udp_send_t)
    public:
        MANAPICORE_EV_DEFAULT(udp_send, uv_udp_send_t)

        udp_send ();

        int bind (uv_udp_t *stream, const uv_buf_t *buf, uint32_t nbufs, uv_udp_send_cb cb, const sockaddr *addr) MANAPICORE_NOEXCEPT;
        int bind (uv_udp_t *stream, const uv_buf_t *buf, uint32_t nbufs, const sockaddr *addr) MANAPICORE_NOEXCEPT;
    private:
        uv_udp_send_t m_s;
    };

    class prepare {
        MANAPICORE_EV_DEFAULT_PRIVATE_VAR(prepare, uv_prepare_t)
    public:
        MANAPICORE_EV_DEFAULT(prepare, uv_prepare_t)

        prepare ();

        int bind(loop_ref loop) MANAPICORE_NOEXCEPT;

        int start () MANAPICORE_NOEXCEPT;
        int start (uv_prepare_cb cb) MANAPICORE_NOEXCEPT;

        int stop () MANAPICORE_NOEXCEPT;
    private:
        uv_prepare_t m_s;
    };

    class timer {
        MANAPICORE_EV_DEFAULT_PRIVATE_VAR(timer, uv_timer_t)
    public:
        MANAPICORE_EV_DEFAULT(timer, uv_timer_t)

        timer ();

        int bind(loop_ref loop) MANAPICORE_NOEXCEPT;

        int start (uint64_t timeout, uint64_t repeat) MANAPICORE_NOEXCEPT;

        int start (uint64_t timeout, uint64_t repeat, uv_timer_cb cb) MANAPICORE_NOEXCEPT;

        int stop () MANAPICORE_NOEXCEPT;

        int again () MANAPICORE_NOEXCEPT;

        void repeat (uint64_t repeat)  MANAPICORE_NOEXCEPT;

        MANAPICORE_NODISCARD uint64_t repeat () const MANAPICORE_NOEXCEPT;

        MANAPICORE_NODISCARD uint64_t due_in () const MANAPICORE_NOEXCEPT;
    private:
        uv_timer_t m_s;
    };

    class fs {
        MANAPICORE_EV_DEFAULT_PRIVATE_VAR(fs, uv_fs_t)
    public:
        MANAPICORE_EV_DEFAULT(fs, uv_fs_t)

        fs (loop_ref loop);

        int cancel () MANAPICORE_NOEXCEPT;

        int open (const char *path, int flags, int mode, uv_fs_cb open_cb) MANAPICORE_NOEXCEPT;

        int open (const char *path, int flags, int mode) MANAPICORE_NOEXCEPT;

        int read (ev::file fileno, const uv_buf_t *buff, uint32_t nbuff, int64_t offset, uv_fs_cb read_cb) MANAPICORE_NOEXCEPT;

        int read (ev::file fileno, const uv_buf_t *buff, uint32_t nbuff, int64_t offset) MANAPICORE_NOEXCEPT;

        int write (ev::file fileno, const uv_buf_t *buff, uint32_t nbuff, int64_t offset, uv_fs_cb write_cb) MANAPICORE_NOEXCEPT;

        int write (ev::file fileno, const uv_buf_t *buff, uint32_t nbuff, int64_t offset) MANAPICORE_NOEXCEPT;

        static ssize_t try_write (ev::file fileno, const void *buff, std::size_t nbuff, int64_t offset) MANAPICORE_NOEXCEPT;

        static ssize_t try_read (ev::file fileno, void *buff, std::size_t nbuff, int64_t offset) MANAPICORE_NOEXCEPT;

        int close (ev::file fileno, uv_fs_cb close_cb) MANAPICORE_NOEXCEPT;

        int close (ev::file fileno) MANAPICORE_NOEXCEPT;

        int unlink (const char *path, uv_fs_cb unlink_cb) MANAPICORE_NOEXCEPT;

        int unlink (const char *path) MANAPICORE_NOEXCEPT;

        int mkdir (const char *path, int mode, uv_fs_cb mkdir_cb) MANAPICORE_NOEXCEPT;

        int mkdir (const char *path, int mode) MANAPICORE_NOEXCEPT;

        int mkdtemp (const char *path, uv_fs_cb mkdtemp_cb) MANAPICORE_NOEXCEPT;

        int mkdtemp (const char *path) MANAPICORE_NOEXCEPT;

        int mkstemp (const char *path, uv_fs_cb mkstemp_cb) MANAPICORE_NOEXCEPT;

        int mkstemp (const char *path) MANAPICORE_NOEXCEPT;

        int rmdir (const char *path, uv_fs_cb rmdir_cb) MANAPICORE_NOEXCEPT;

        int rmdir (const char *path) MANAPICORE_NOEXCEPT;

        int opendir (const char *path, uv_fs_cb opendir) MANAPICORE_NOEXCEPT;

        int opendir (const char *path) MANAPICORE_NOEXCEPT;

        int closedir (ev::dir_t * dir, uv_fs_cb closedir_cb) MANAPICORE_NOEXCEPT;

        int closedir (ev::dir_t * dir) MANAPICORE_NOEXCEPT;

        int readdir (ev::dir_t * dir, uv_fs_cb readdir_cb) MANAPICORE_NOEXCEPT;

        int readdir (ev::dir_t * dir) MANAPICORE_NOEXCEPT;

        int scandir (const char *path, int flags, uv_fs_cb scandir_cb) MANAPICORE_NOEXCEPT;

        int scandir (const char *path, int flags) MANAPICORE_NOEXCEPT;

        int scandir_next (ev::dirent_t *dir) MANAPICORE_NOEXCEPT;

        int stat (const char *path, uv_fs_cb stat_cb) MANAPICORE_NOEXCEPT;

        int stat (const char *path) MANAPICORE_NOEXCEPT;

        int fstat (ev::file file, uv_fs_cb fstat_cb) MANAPICORE_NOEXCEPT;

        int fstat (ev::file file) MANAPICORE_NOEXCEPT;

        int lstat (const char *path, uv_fs_cb lstat_cb) MANAPICORE_NOEXCEPT;

        int lstat (const char *path) MANAPICORE_NOEXCEPT;

        int statfs (const char *path, uv_fs_cb statfs_cb) MANAPICORE_NOEXCEPT;

        int statfs (const char *path) MANAPICORE_NOEXCEPT;

        int rename (const char *path, const char *new_path, uv_fs_cb cb) MANAPICORE_NOEXCEPT;

        int rename (const char *path, const char *new_path) MANAPICORE_NOEXCEPT;

        int fsync (ev::file file, uv_fs_cb cb) MANAPICORE_NOEXCEPT;

        int fsync (ev::file file) MANAPICORE_NOEXCEPT;

        int fdatasync (ev::file file, uv_fs_cb cb) MANAPICORE_NOEXCEPT;

        int fdatasync (ev::file file) MANAPICORE_NOEXCEPT;

        int ftruncate (ev::file file, int64_t off, uv_fs_cb cb) MANAPICORE_NOEXCEPT;

        int ftruncate (ev::file file, int64_t off) MANAPICORE_NOEXCEPT;

        int copyfile (const char *path1, const char *path2, int flags, uv_fs_cb cb) MANAPICORE_NOEXCEPT;

        int copyfile (const char *path1, const char *path2, int flags) MANAPICORE_NOEXCEPT;

        int sendfile (ev::file outfd, ev::file infd, int64_t off, size_t length, uv_fs_cb cb) MANAPICORE_NOEXCEPT;

        int sendfile (ev::file outfd, ev::file infd, int64_t off, size_t length) MANAPICORE_NOEXCEPT;

        int access (const char *path, int mode, uv_fs_cb cb) MANAPICORE_NOEXCEPT;

        int access (const char *path, int mode) MANAPICORE_NOEXCEPT;

        int chmod (const char *path, int mode, uv_fs_cb cb) MANAPICORE_NOEXCEPT;

        int chmod (const char *path, int mode) MANAPICORE_NOEXCEPT;

        int fchmod (ev::file file, int mode, uv_fs_cb cb) MANAPICORE_NOEXCEPT;

        int fchmod (ev::file file, int mode) MANAPICORE_NOEXCEPT;

        int utime (const char *path, double atime, double mtime, uv_fs_cb cb) MANAPICORE_NOEXCEPT;

        int utime (const char *path, double atime, double mtime) MANAPICORE_NOEXCEPT;

        int futime (ev::file file, double atime, double mtime, uv_fs_cb cb) MANAPICORE_NOEXCEPT;

        int futime (ev::file file, double atime, double mtime) MANAPICORE_NOEXCEPT;

        int lutime (const char *path, double atime, double mtime, uv_fs_cb cb) MANAPICORE_NOEXCEPT;

        int lutime (const char *path, double atime, double mtime) MANAPICORE_NOEXCEPT;

        int link (const char *path, const char *new_path, uv_fs_cb cb) MANAPICORE_NOEXCEPT;

        int link (const char *path, const char *new_path) MANAPICORE_NOEXCEPT;

        int symlink (const char *path, const char *new_path, int flags, uv_fs_cb cb) MANAPICORE_NOEXCEPT;

        int symlink (const char *path, const char *new_path, int flags) MANAPICORE_NOEXCEPT;

        int readlink (const char *path, uv_fs_cb cb) MANAPICORE_NOEXCEPT;

        int readlink (const char *path) MANAPICORE_NOEXCEPT;

        int realpath (const char *path, uv_fs_cb cb) MANAPICORE_NOEXCEPT;

        int realpath (const char *path) MANAPICORE_NOEXCEPT;

        int chown (const char *path, uid_t uid, gid_t gid, uv_fs_cb cb) MANAPICORE_NOEXCEPT;

        int chown (const char *path, uid_t uid, gid_t gid) MANAPICORE_NOEXCEPT;

        int fchown (ev::file file, uid_t uid, gid_t gid, uv_fs_cb cb) MANAPICORE_NOEXCEPT;

        int fchown (ev::file file, uid_t uid, gid_t gid) MANAPICORE_NOEXCEPT;

        int lchown (const char *path, uid_t uid, gid_t gid, uv_fs_cb cb) MANAPICORE_NOEXCEPT;

        int lchown (const char *path, uid_t uid, gid_t gid) MANAPICORE_NOEXCEPT;
        
        MANAPICORE_NODISCARD ssize_t result () const MANAPICORE_NOEXCEPT;

        void cleanup () MANAPICORE_NOEXCEPT;
    private:
        uv_fs_t m_s;
        loop_ref m_loop;
    };

    class random {
        MANAPICORE_EV_DEFAULT_PRIVATE_VAR(random, uv_random_t)
    public:
        MANAPICORE_EV_DEFAULT(random, uv_random_t)

        random ();

        int cancel () MANAPICORE_NOEXCEPT;

        int bind (loop_ref loop, char *buff, std::size_t size, uv_random_cb cb) MANAPICORE_NOEXCEPT;

        int bind (loop_ref loop, char *buff, std::size_t size) MANAPICORE_NOEXCEPT;
    private:
        uv_random_t m_s;
    };

    class getaddrinfo {
        MANAPICORE_EV_DEFAULT_PRIVATE_VAR(getaddrinfo, uv_getaddrinfo_t)
    public:
        MANAPICORE_EV_DEFAULT(getaddrinfo, uv_getaddrinfo_t)

        getaddrinfo ();

        int cancel () MANAPICORE_NOEXCEPT;

        int bind (loop_ref loop, const char *node, const char *service, const struct addrinfo *hints, uv_getaddrinfo_cb getaddrinfo_cb) MANAPICORE_NOEXCEPT;

        int bind (loop_ref loop, const char *node, const char *service, const struct addrinfo *hints) MANAPICORE_NOEXCEPT;

        static void free (::addrinfo *n) MANAPICORE_NOEXCEPT;
    private:
        uv_getaddrinfo_t m_s;
    };

    class getnameinfo {
        MANAPICORE_EV_DEFAULT_PRIVATE_VAR(getnameinfo, uv_getnameinfo_t)
    public:
        MANAPICORE_EV_DEFAULT(getnameinfo, uv_getnameinfo_t)

        getnameinfo ();

        int cancel () MANAPICORE_NOEXCEPT;

        int bind (loop_ref loop, const sockaddr *addr, int flags, uv_getnameinfo_cb cb) MANAPICORE_NOEXCEPT;

        int bind (loop_ref loop, const sockaddr *addr, int flags) MANAPICORE_NOEXCEPT;
    private:
        uv_getnameinfo_t m_s;
    };

    class work {
        MANAPICORE_EV_DEFAULT_PRIVATE_VAR(work, uv_work_t)
    public:
        MANAPICORE_EV_DEFAULT(work, uv_work_t)

        work();

        int cancel () MANAPICORE_NOEXCEPT;

        int bind (loop_ref loop, uv_work_cb cb, uv_after_work_cb after_cb) MANAPICORE_NOEXCEPT;

        int bind (loop_ref loop) MANAPICORE_NOEXCEPT;
    private:
        uv_work_t m_s;
    };

    using shared_async = std::shared_ptr<async>;
    using shared_tcp = std::shared_ptr<tcp>;
    using shared_udp = std::shared_ptr<udp>;
    using shared_check = std::shared_ptr<check>;
    using shared_prepare = std::shared_ptr<prepare>;
    using shared_idle = std::shared_ptr<idle>;
    using shared_random = std::shared_ptr<random>;
    using shared_fs = std::shared_ptr<fs>;
    using shared_timer = std::shared_ptr<timer>;
    using shared_io = std::shared_ptr<io>;
    using shared_write = std::shared_ptr<write>;
    using shared_udp_send = std::shared_ptr<udp_send>;
    using shared_getaddrinfo = std::shared_ptr<getaddrinfo>;
    using shared_getnameinfo = std::shared_ptr<getnameinfo>;
    using shared_work = std::shared_ptr<work>;

    const char *strerror (int errnum) MANAPICORE_NOEXCEPT;

    const char *namerror (int errnum) MANAPICORE_NOEXCEPT;

    std::size_t hrtime () MANAPICORE_NOEXCEPT;
}

namespace manapi::ev {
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

        status (manapi::errc code, std::string_view msg, int syserr);

        status (manapi::errc code, std::string_view msg, int syserr, va_list args);

        status (manapi::errc code, std::string msg, int syserr);

        status (manapi::errc code, const char * msg, int syserr);

        status (status &&n) MANAPICORE_NOEXCEPT;

        status &operator=(status &&n) MANAPICORE_NOEXCEPT;

        status (manapi::status &&n) MANAPICORE_NOEXCEPT;

        status &operator=(manapi::status &&n) MANAPICORE_NOEXCEPT;

        status (const status &n);

        status &operator=(const status &n);

        MANAPICORE_NODISCARD std::string fullmsg() const override;

        /**
         * Get the system code error
         * @return the system code error
         */
        MANAPICORE_NODISCARD int syserr () const;

        /**
         * Get the system name error
         * @return the system name error
         */
        MANAPICORE_NODISCARD std::string_view sysname () const;

        /**
         * Get the system msg error
         * @return the system msg error
         */
        MANAPICORE_NODISCARD std::string_view sysmsg () const;
    private:
        /* the system error code */
        int m_syserr;
    };

    template<typename T, typename E = manapi::ev::status>
    class status_or final : public manapi::status_or<T, E> {
    public:
        /**
         * Initialize the status_or() instence
         * @param n the status error
         */
        status_or (const ev::status &n) : manapi::status_or<T, E>(n) {}

        status_or (ev::status &&n) : manapi::status_or<T, E>(std::forward<decltype(n)>(n)) {}

        status_or (T &&n) : manapi::status_or<T, E>(std::forward<decltype(n)>(n)) {}

        status_or (const T &n) : manapi::status_or<T, E>(n) {}

        status_or(status_or &&n) MANAPICORE_NOEXCEPT = default;

        status_or&operator=(status_or &&n) MANAPICORE_NOEXCEPT = default;

        /**
         * Get the system code error
         * @return the system code error
         */
        MANAPICORE_NODISCARD int syserr () const {
            return this->err_.syserr();
        }

        /**
         * Get the system name error
         * @return the system name error
         */
        MANAPICORE_NODISCARD std::string_view sysname () const {
            return this->err_.sysname();
        }

        /**
         * Get the system msg error
         * @return the system msg error
         */
        MANAPICORE_NODISCARD std::string_view sysmsg () const {
            return this->err_.sysmsg();
        }
    };

#define MANAPI__EV_STATUS_GEN(label, code, sys_code) \
    inline status status_ ## label (int sys_err = (sys_code)) { return manapi::ev::status (manapi::ERR_ ## code, #label, sys_err); } \
    inline status status_ ## label (std::string_view msg, int sys_err = (sys_code)) { return manapi::ev::status (manapi::ERR_ ## code, msg, sys_err); } \
    inline status status_ ## label (std::string &&msg, int sys_err = (sys_code)) { return manapi::ev::status (manapi::ERR_ ## code, std::forward<decltype(msg)> (msg), sys_err); } \
    inline status status_ ## label (const char * msg, int sys_err = (sys_code)) { return manapi::ev::status (manapi::ERR_ ## code, std::string_view (msg), sys_err); } \
    inline status status_ ## label (std::string_view fmt, int sys_err, ...) { va_list args; va_start(args, sys_err); return manapi::ev::status (manapi::ERR_ ## code, fmt, sys_err, args); va_end(args); }

    MANAPI__EV_STATUS_GEN (ok, OK, 0);
    MANAPI__EV_STATUS_GEN (unknown, UNKNOWN, ERR_UNKNOWN);
    MANAPI__EV_STATUS_GEN (cancelled, CANCELLED, ERR_CANCELED);
    MANAPI__EV_STATUS_GEN (invalid_argument, INVALID_ARGUMENT, ERR_INVAL);
    MANAPI__EV_STATUS_GEN (deadline_exceeded, DEADLINE_EXCEEDED, ERR_CANCELED);
    MANAPI__EV_STATUS_GEN (not_found, NOT_FOUND, ERR_NOENT);
    MANAPI__EV_STATUS_GEN (already_exists, ALREADY_EXISTS, ERR_ALREADY);
    MANAPI__EV_STATUS_GEN (permission_denied, PERMISSION_DENIED, ERR_PERM);
    MANAPI__EV_STATUS_GEN (resource_exhausted, RESOURCE_EXHAUSTED, ERR_BUSY);
    MANAPI__EV_STATUS_GEN (failed_precondition, FAILED_PRECONDITION, ERR_INVAL);
    MANAPI__EV_STATUS_GEN (aborted, ABORTED, ERR_CANCELED);
    MANAPI__EV_STATUS_GEN (unavailable, UNAVAILABLE, ERR_BUSY);
    MANAPI__EV_STATUS_GEN (out_of_range, OUT_OF_RANGE, ERR_OVERFLOW);
    MANAPI__EV_STATUS_GEN (unimplemented, UNIMPLEMENTED, ERR_UNKNOWN);
    MANAPI__EV_STATUS_GEN (internal, INTERNAL, ERR_INTR);
    MANAPI__EV_STATUS_GEN (data_loss, DATA_LOSS, ERR_UNKNOWN);

#undef MANAPI__EV_STATUS_GEN
}

#undef MANAPICORE_EV_CAST_HANDLE
#undef MANAPICORE_EV_DEFAULT_PRIVATE_VAR
#undef MANAPICORE_EV_STREAM
#undef MANAPICORE_EV_CHECK
#undef MANAPICORE_EV_DEFAULT
#undef MANAPICORE_EV_CAST_STREAM