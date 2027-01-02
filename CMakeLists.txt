cmake_minimum_required(VERSION 3.24) # LINK_WHOLE_ARCHIVE, CXX Modules
# cmake_minimum_required(VERSION 3.10)
project(manapicore LANGUAGES CXX VERSION 1.1.1 DESCRIPTION "manapi core")

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)
#set(CMAKE_CXX_VISIBILITY_PRESET hidden)
#set(CMAKE_VISIBILITY_INLINES_HIDDEN TRUE)

cmake_policy(SET CMP0091 NEW)
cmake_policy(SET CMP0070 NEW)

function(manapi_opt var value)
    if(NOT DEFINED ${var})
        set(${var} "${value}" CACHE STRING "Default value for ${var}")
    endif()
endfunction()

OPTION(MANAPICORE_BUILD_PROFILE "Ready Build Profile" "none")

if (MANAPICORE_BUILD_PROFILE STREQUAL "bs1-debug" OR MANAPICORE_BUILD_PROFILE STREQUAL "bs1")

    if (MANAPICORE_BUILD_PROFILE STREQUAL "bs1-debug")
        manapi_opt(CMAKE_BUILD_TYPE "Debug")
    else()
        manapi_opt(CMAKE_BUILD_TYPE "Release")
    endif()

    manapi_opt(MANAPICORE_BUILD_TYPE "lib")
    manapi_opt(MANAPICORE_BUILD_METHOD "fetch")
    manapi_opt(MANAPICORE_DEPENDENCY_FETCH_SHARED OFF)
    manapi_opt(MANAPICORE_BROTLI_DEPENDENCY_FETCH_ONLY ON)
    manapi_opt(MANAPICORE_BROTLI_DEPENDENCY ON)
    manapi_opt(MANAPICORE_ZSTD_DEPENDENCY ON)
    manapi_opt(MANAPICORE_ZSTD_DEPENDENCY_FETCH_ONLY ON)
    manapi_opt(MANAPICORE_ZLIB_DEPENDENCY ON)
    manapi_opt(MANAPICORE_ZLIB_DEPENDENCY_FETCH_ONLY ON)
    manapi_opt(MANAPICORE_CURL_DEPENDENCY ON)
    manapi_opt(MANAPICORE_CURL_DEPENDENCY_FETCH_ONLY ON)
    manapi_opt(MANAPICORE_WOLFSSL_DEPENDENCY ON)
    manapi_opt(MANAPICORE_WOLFSSL_DEPENDENCY_FETCH_ONLY ON)
    manapi_opt(MANAPICORE_NGHTTP2_DEPENDENCY ON)
    manapi_opt(MANAPICORE_NGHTTP2_DEPENDENCY_FETCH_ONLY ON)
    manapi_opt(MANAPICORE_STD_BACKTRACE_DEPENDENCY OFF)
    manapi_opt(MANAPICORE_OPENSSL_DEPENDENCY OFF)
    manapi_opt(MANAPICORE_GMP_DEPENDENCY OFF)
    manapi_opt(MANAPICORE_GMP_DEPENDENCY_FETCH_ONLY OFF)
    manapi_opt(BUILD_SHARED_LIBS OFF)
    manapi_opt(MANAPICORE_CURL_DEPENDENCY_FETCH_BUILD "minimum;wolfssl;nghttp2;zstd;brotli")
endif()

if (CMAKE_VERSION VERSION_GREATER_EQUAL "3.24.0")
    cmake_policy(SET CMP0135 NEW)
endif ()

include(CTest)
include(GNUInstallDirs)

if (WIN32)
    set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
endif()

if (NOT CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME)
    message(STATUS "This project has a top-level one called [${CMAKE_PROJECT_NAME}]")
else ()
    message(STATUS "This project is a top-level one")
endif ()

OPTION(BUILD_SHARED_LIBS "Build shared libs" OFF)
OPTION(MANAPICORE_GMP_DEPENDENCY "BigInt support by GMP" ON)
OPTION(MANAPICORE_CURL_DEPENDENCY "Fetch support by CURL" ON)
OPTION(MANAPICORE_CURL_STATIC "cURL is linked statically (defines CURL_STATICLIB)" OFF)
OPTION(MANAPICORE_ZLIB_DEPENDENCY "Compress support by zlib" ON)
OPTION(MANAPICORE_JSON_DEBUG "JSON debug variables" ON)
OPTION(MANAPICORE_QUICHE_DEPENDENCY "The QUIC Implementation by Cloudflare" ON)
OPTION(MANAPICORE_TQUIC_DEPENDENCY "The QUIC Implementation by Tencent" ON)
OPTION(MANAPICORE_MSQUIC_DEPENDENCY "The QUIC Implementation by Microsoft" ON)
OPTION(MANAPICORE_OPENSSL_DEPENDENCY "TLS, QUIC and etc implementations by OpenSSL" ON)
OPTION(MANAPICORE_WOLFSSL_DEPENDENCY "TLS, QUIC and etc implementations by WolfSSL" ON)
OPTION(MANAPICORE_BROTLI_DEPENDENCY "Brotli Enabled" ON)
OPTION(MANAPICORE_ZSTD_DEPENDENCY "ZSTD Enabled" ON)
OPTION(MANAPICORE_BUILD_METHOD "Build method" "default")
OPTION(MANAPICORE_WOLFSSL_WITH_ALPN "WolfSSL with ALPN" ON)
OPTION(MANAPICORE_NGHTTP2_DEPENDENCY "libnghttp2 by nghttp2" ON)
OPTION(MANAPICORE_CPPTRACE_DEPENDENCY "Stack Tracing c++" OFF)
OPTION(MANAPICORE_DEPENDENCY_FETCH_SHARED "Build Shared Dependency" ON)
OPTION(MANAPICORE_STD_BACKTRACE_DEPENDENCY "backtrace utils by std" ON)
OPTION(MANAPICORE_OPENSSL_SYSTEM_DISABLE "Disable default OpenSSL" OFF)
OPTION(MANAPICORE_CURL_SYSTEM_DISABLE "Disable default cURL" OFF)
OPTION(MANAPICORE_NGHTTP2_SYSTEM_DISABLE "Disable default nghttp2" OFF)
OPTION(MANAPICORE_DISABLE_TRACE "Disable Trace Debug" OFF)
OPTION(MANAPICORE_DISABLE_TRACE_HARD "Disable Trace Hard Debug" OFF)
OPTION(MANAPICORE_QT_DEPENDENCY "Qt dependency" OFF)
OPTION(MANAPICORE_DEPENDENCY_FETCH_OUTPUT "Output Directory For Libraries" OFF)
OPTION(MANAPICORE_BUILD_TYPE "Build result: binary or library" "lib")
OPTION(MANAPICORE_INSTALL_ARCH "/x86_64-linux-gnu for example" "")
OPTION(MANAPICORE_ENABLE_TESTS "Enable Tests" OFF)
OPTION(MANAPICORE_STRICT_BUILD "Strict Build" OFF)
OPTION(MANAPICORE_UNITY_BUILD "Unity Build" OFF)

OPTION(MANAPICORE_CURL_DEPENDENCY_FETCH_BUILD "curl build fetch parameters" "default")

set(MANAPICORE_FETCH_DEPS__LIST NGHTTP2 LIBUV WOLFSSL GMP CURL BROTLI ZSTD ZLIB)

foreach(MANAPICORE_FETCH__ITEM IN LISTS MANAPICORE_FETCH_DEPS__LIST)
    option(MANAPICORE_${MANAPICORE_FETCH__ITEM}_DEPENDENCY_FETCH_ONLY "${MANAPICORE_FETCH__ITEM} Dependency using fetch" OFF)
    option(MANAPICORE_${MANAPICORE_FETCH__ITEM}_DEPENDENCY_FETCH      "${MANAPICORE_FETCH__ITEM} Dependency using fetch" OFF)
endforeach()

foreach(MANAPICORE_FETCH__ITEM IN LISTS MANAPICORE_FETCH_DEPS__LIST)
    if(MANAPICORE_${MANAPICORE_FETCH__ITEM}_DEPENDENCY_FETCH_ONLY)
        set(MANAPICORE_${MANAPICORE_FETCH__ITEM}_DEPENDENCY_FETCH ON)
    endif()
    message(STATUS "MANAPICORE_${MANAPICORE_FETCH__ITEM}_DEPENDENCY_FETCH=${MANAPICORE_${MANAPICORE_FETCH__ITEM}_DEPENDENCY_FETCH} ONLY=${MANAPICORE_${MANAPICORE_FETCH__ITEM}_DEPENDENCY_FETCH_ONLY}")
endforeach()

unset(MANAPICORE_FETCH_DEPS__LIST)
unset(MANAPICORE_FETCH__ITEM)

OPTION(CMAKE_BUILD_TYPE "Library build type" "Release")
message(STATUS "C++ Stack Tracing: ${MANAPICORE_CPPTRACE_DEPENDENCY}")
message(STATUS "MANAPICORE_BUILD_METHOD: ${MANAPICORE_BUILD_METHOD}")
message(STATUS "The QUIC Implementation by Cloudflare: ${MANAPICORE_QUICHE_DEPENDENCY}")
message(STATUS "The QUIC Implementation by Tencent: ${MANAPICORE_TQUIC_DEPENDENCY}")
message(STATUS "The QUIC Implementation by Microsoft: ${MANAPICORE_MSQUIC_DEPENDENCY}")
message(STATUS "TLS, QUIC and etc implementations by OpenSSL: ${MANAPICORE_OPENSSL_DEPENDENCY}")
message(STATUS "TLS, QUIC and etc implementations by WolfSSL: ${MANAPICORE_WOLFSSL_DEPENDENCY}")
message(STATUS "BigInt support by GMP: ${MANAPICORE_GMP_DEPENDENCY}")
message(STATUS "Fetch support by CURL: ${MANAPICORE_CURL_DEPENDENCY}")
message(STATUS "Some compresses support by zlib: ${MANAPICORE_ZLIB_DEPENDENCY}")
message(STATUS "libnghttp2 by nghttp2: ${MANAPICORE_NGHTTP2_DEPENDENCY}")
message(STATUS "qt dependency: ${MANAPICORE_QT_DEPENDENCY}")

set(MANAPICORE_GMP_DEPENDENCY_OBJ OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


if(MANAPICORE_STRICT_BUILD)
    if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(
                -Werror
                -Wconversion
                -Wsign-conversion
                -Wsign-compare
                -Wfloat-conversion
                -Wno-subobject-linkage
                -Wno-unused-parameter
                # GCC 15+ false positives on inlined STL dtors (e.g. ~form_data
                # -> std::_Rb_tree::_M_begin_node); the warning stays visible
                -Wno-error=maybe-uninitialized
        )
    else()
        add_compile_options(/WX /wd4100)
    endif()
endif()

if (MANAPICORE_STRICT_MEM)
    if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(
                -fsanitize=address
                -fstack-protector-strong
        )
        add_link_options(
                -fsanitize=address
        )
    else()
#        add_compile_options(/WX /Zi /fsanitize=address)
    endif()
else()
    if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-fno-sanitize=address)
        add_link_options(-fno-sanitize=address)
    endif()
endif()

if (MANAPICORE_BUILD_METHOD STREQUAL "conan")
    message(STATUS "Build method: conan")

    find_package(libuv REQUIRED)

    if (MANAPICORE_GMP_DEPENDENCY)
        find_package(gmp REQUIRED)
    endif ()

    if (MANAPICORE_ZLIB_DEPENDENCY)
        find_package(ZLIB REQUIRED)
    endif ()

    if (MANAPICORE_CURL_DEPENDENCY)
        find_package(CURL REQUIRED)
    endif ()

    if (MANAPICORE_QUICHE_DEPENDENCY)
        find_package(quiche REQUIRED)
    endif ()

    if (MANAPICORE_TQUIC_DEPENDENCY)
        find_package(tquic REQUIRED)
    endif ()

    if (MANAPICORE_WOLFSSL_DEPENDENCY)
        find_package(wolfssl REQUIRED)
    endif ()

    if (MANAPICORE_OPENSSL_DEPENDENCY)
        find_package(OpenSSL REQUIRED)
    endif ()

    if (MANAPICORE_BROTLI_DEPENDENCY)
        find_package(brotli REQUIRED)
    endif ()

    if (MANAPICORE_ZSTD_DEPENDENCY)
        find_package(zstd REQUIRED)
    endif ()


    if (MANAPICORE_NGHTTP2_DEPENDENCY)
        find_package(libnghttp2 REQUIRED)
    endif ()

    if (MANAPICORE_CPPTRACE_DEPENDENCY)
        find_package(cpptrace REQUIRED)
    endif ()

    if (MANAPICORE_BUILD_TYPE STREQUAL "exe")
        # For Testing
        find_package(PostgreSQL)
    endif ()
else ()
    include(FetchContent)
    include(ExternalProject)

    set(MANAPICORE_DEPS_PREFIX "${CMAKE_BINARY_DIR}/deps")
    set(MANAPICORE_PATCHES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/cmake/patches")

    message(STATUS "Build method: ${MANAPICORE_BUILD_METHOD}")

    set(MANAPICORE_DEPENDENCY_FETCH OFF)

    if (MANAPICORE_BUILD_METHOD STREQUAL "fetch")
        set(MANAPICORE_DEPENDENCY_FETCH ON)
    endif ()

    find_package(PkgConfig)

    # include finders
    # include(./cmake/FindLibev.cmake)

    if (MANAPICORE_BUILD_TYPE STREQUAL "exe")
        find_package(PostgreSQL)
    endif()

    include(./cmake/FindLibuv.cmake)

    # set (LIBUV_FOUND OFF)
    if (NOT LIBUV_FOUND OR MANAPICORE_LIBUV_DEPENDENCY_FETCH_ONLY)
        if (MANAPICORE_DEPENDENCY_FETCH)
            set(MANAPICORE_LIBUV_INSTALL_DIR ${MANAPICORE_DEPS_PREFIX}/${CMAKE_INSTALL_LIBDIR}/libuv)
            set(MANAPICORE_ZLIB_SHARED_LIBRARY_PREFIX "${CMAKE_SHARED_LIBRARY_PREFIX}")
            set(MANAPICORE_ZLIB_STATIC_LIBRARY_PREFIX "${CMAKE_STATIC_LIBRARY_PREFIX}")

            if (WIN32)
                set(MANAPICORE_ZLIB_SHARED_LIBRARY_PREFIX "lib")
                set(MANAPICORE_ZLIB_STATIC_LIBRARY_PREFIX "lib")
            endif()

            if (MANAPICORE_DEPENDENCY_FETCH_SHARED)
                set(MANAPICORE_LIBUV_LIBNAME "${MANAPICORE_ZLIB_SHARED_LIBRARY_PREFIX}uv${CMAKE_SHARED_LIBRARY_SUFFIX}")
            else ()
                set(MANAPICORE_LIBUV_LIBNAME "${MANAPICORE_ZLIB_STATIC_LIBRARY_PREFIX}uv${CMAKE_STATIC_LIBRARY_SUFFIX}")
            endif ()

            if (MANAPICORE_DEPENDENCY_FETCH_OUTPUT)
                set(LIBUV_LIBRARIES "${MANAPICORE_DEPENDENCY_FETCH_OUTPUT}/uv/${MANAPICORE_LIBUV_LIBNAME}")
            else ()
                set(LIBUV_LIBRARIES "${MANAPICORE_LIBUV_INSTALL_DIR}/${CMAKE_INSTALL_LIBDIR}/${MANAPICORE_LIBUV_LIBNAME}")
            endif ()

            set(LIBUV_INCLUDE_DIRS $<BUILD_INTERFACE:${MANAPICORE_LIBUV_INSTALL_DIR}/include>)
            set(LIBUV_FOUND ON)

            ExternalProject_Add(
                    libuv
                    PREFIX "${MANAPICORE_DEPS_PREFIX}"
                    DOWNLOAD_NAME libuv-v1.53.0.tar.gz
                    URL https://github.com/libuv/libuv/archive/refs/tags/v1.53.0.tar.gz
                    URL_HASH SHA256=279f3f67a24bb9921fe999ca6cd5e332fade8d515873ef9ba054b70e70a31d9e
                    USES_TERMINAL_DOWNLOAD TRUE
                    CMAKE_ARGS
                    -DCMAKE_INSTALL_PREFIX:PATH=${MANAPICORE_LIBUV_INSTALL_DIR}
                    -DBUILD_SHARED_LIBS=${MANAPICORE_DEPENDENCY_FETCH_SHARED}
                    BUILD_BYPRODUCTS "${LIBUV_LIBRARIES}"
            )
            set(MANAPICORE_LIBUV_DEPENDENCY_FETCH ON)
        else()
            message(FATAL "libuv not found")
        endif ()
    endif ()

    if (MANAPICORE_QT_DEPENDENCY)
        find_package(Qt6 COMPONENTS Core Widgets Quick)
        if (Qt6_FOUND)
            set(CMAKE_AUTOMOC ON)
        else ()
            message(STATUS "qt6 not found")
            set(MANAPICORE_QT_DEPENDENCY OFF)
        endif ()
    endif ()

    if (MANAPICORE_GMP_DEPENDENCY)
        pkg_check_modules(GMP gmp)
        # set(GMP_FOUND OFF)

        set(MANAPICORE_GMP_DEPENDENCY_FETCH OFF)
        if (NOT GMP_FOUND OR MANAPICORE_GMP_DEPENDENCY_FETCH_ONLY)
            if (MANAPICORE_DEPENDENCY_FETCH)
                set(MANAPICORE_GMP_INSTALL_DIR ${MANAPICORE_DEPS_PREFIX}/${CMAKE_INSTALL_LIBDIR}/gmp)
                if (MANAPICORE_DEPENDENCY_FETCH_SHARED)
                    set(MANAPICORE_GMP_LIBNAME "${CMAKE_SHARED_LIBRARY_PREFIX}gmp${CMAKE_SHARED_LIBRARY_SUFFIX}")
                else ()
                    set(MANAPICORE_GMP_LIBNAME "${CMAKE_STATIC_LIBRARY_PREFIX}gmp${CMAKE_STATIC_LIBRARY_SUFFIX}")
                endif ()

                if (MANAPICORE_DEPENDENCY_FETCH_OUTPUT)
                    set(GMP_LIBRARIES "${MANAPICORE_DEPENDENCY_FETCH_OUTPUT}/gmp/${MANAPICORE_GMP_LIBNAME}")
                else ()
                    set(GMP_LIBRARIES "${MANAPICORE_GMP_INSTALL_DIR}/lib/${MANAPICORE_GMP_LIBNAME}")
                endif ()

                set(GMP_INCLUDE_DIRS $<BUILD_INTERFACE:${MANAPICORE_GMP_INSTALL_DIR}/include>)
                set(GMP_FOUND ON)

                ExternalProject_Add(
                        gmp
                        PREFIX "${MANAPICORE_DEPS_PREFIX}"
                        DOWNLOAD_NAME gmp.tar.gz
                        URL https://ftp.gnu.org/gnu/gmp/gmp-6.3.0.tar.bz2 https://gmplib.org/download/gmp/gmp-6.3.0.tar.bz2
                        URL_HASH SHA256=ac28211a7cfb609bae2e2c8d6058d66c8fe96434f740cf6fe2e47b000d1c20cb
                        USES_TERMINAL_DOWNLOAD TRUE
                        PATCH_COMMAND patch -p1 --directory "${MANAPICORE_DEPS_PREFIX}/src/gmp" < "${MANAPICORE_PATCHES_DIR}/gmp-3.5.0-0001-configure.patch"
                        CONFIGURE_COMMAND sh ./../gmp/configure --prefix=${MANAPICORE_GMP_INSTALL_DIR}
                        $<$<BOOL:${MANAPICORE_DEPENDENCY_FETCH_SHARED}>:--enable-shared=True>
                        $<$<BOOL:${MANAPICORE_DEPENDENCY_FETCH_SHARED}>:--enable-static=False>
                        $<$<NOT:$<BOOL:${MANAPICORE_DEPENDENCY_FETCH_SHARED}>>:--enable-shared=False>
                        $<$<NOT:$<BOOL:${MANAPICORE_DEPENDENCY_FETCH_SHARED}>>:--enable-static=True>
                        BUILD_COMMAND make
                        TEST_COMMAND ""
                        INSTALL_COMMAND make install
                        INSTALL_DIR "${MANAPICORE_GMP_INSTALL_DIR}"
                        BUILD_BYPRODUCTS "${GMP_LIBRARIES}"
                )
                set(MANAPICORE_GMP_DEPENDENCY_FETCH ON)
            else ()
                set(MANAPICORE_GMP_DEPENDENCY OFF)
            endif ()
        endif ()
    endif ()

    if (MANAPICORE_ZLIB_DEPENDENCY)
        pkg_check_modules(ZLIB zlib)
        #set(ZLIB_FOUND OFF)
        set(MANAPICORE_ZLIB_DEPENDENCY_FETCH OFF)
        if (NOT ZLIB_FOUND OR MANAPICORE_ZLIB_DEPENDENCY_FETCH_ONLY)
            if (MANAPICORE_DEPENDENCY_FETCH)

                set(MANAPICORE_ZLIB_DEBUG_SUFFIX "")
                if (WIN32)
                    if (CMAKE_BUILD_TYPE STREQUAL "Debug")
                        set(MANAPICORE_ZLIB_DEBUG_SUFFIX "libstaticd")
                    else()
                        set(MANAPICORE_ZLIB_DEBUG_SUFFIX "libstatic")
                    endif()
                endif()

                set(MANAPICORE_ZLIB_SHARED_LIBRARY_PREFIX "${CMAKE_SHARED_LIBRARY_PREFIX}")
                set(MANAPICORE_ZLIB_STATIC_LIBRARY_PREFIX "${CMAKE_STATIC_LIBRARY_PREFIX}")

                set(MANAPICORE_ZLIB_INSTALL_DIR ${MANAPICORE_DEPS_PREFIX}/${CMAKE_INSTALL_LIBDIR}/zlib)
                if (MANAPICORE_DEPENDENCY_FETCH_SHARED)
                    set(MANAPICORE_ZLIB_LIBNAME "${MANAPICORE_ZLIB_SHARED_LIBRARY_PREFIX}z${MANAPICORE_ZLIB_DEBUG_SUFFIX}${CMAKE_SHARED_LIBRARY_SUFFIX}")
                else ()
                    set(MANAPICORE_ZLIB_LIBNAME "${MANAPICORE_ZLIB_STATIC_LIBRARY_PREFIX}z${MANAPICORE_ZLIB_DEBUG_SUFFIX}${CMAKE_STATIC_LIBRARY_SUFFIX}")
                endif ()

                if (MANAPICORE_DEPENDENCY_FETCH_OUTPUT)
                    set(ZLIB_LIBRARIES "${MANAPICORE_DEPENDENCY_FETCH_OUTPUT}/z/${MANAPICORE_ZLIB_LIBNAME}")
                else ()
                    # NOTE: zlib's CMake installs into lib/ regardless of
                    # CMAKE_INSTALL_LIBDIR
                    set(ZLIB_LIBRARIES "${MANAPICORE_ZLIB_INSTALL_DIR}/lib/${MANAPICORE_ZLIB_LIBNAME}")
                endif ()

                set(ZLIB_INCLUDE_DIRS $<BUILD_INTERFACE:${MANAPICORE_ZLIB_INSTALL_DIR}/include>)
                set(ZLIB_FOUND ON)

                ExternalProject_Add(
                        zlib
                        PREFIX "${MANAPICORE_DEPS_PREFIX}"
                        DOWNLOAD_NAME zlib.tar.gz
                        URL https://zlib.net/fossils/zlib-1.3.1.tar.gz https://github.com/madler/zlib/releases/download/v1.3.1/zlib-1.3.1.tar.gz
                        URL_HASH SHA256=9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23
                        CMAKE_ARGS
                        -DCMAKE_INSTALL_PREFIX:PATH=${MANAPICORE_ZLIB_INSTALL_DIR}
                        -DZLIB_BUILD_EXAMPLES=OFF
                        -DSKIP_INSTALL_ALL=OFF
                        -DSKIP_INSTALL_LIBRARIES=OFF
                        -DSKIP_INSTALL_HEADERS=OFF
                        -DSKIP_INSTALL_FILES=ON
                        -DBUILD_SHARED_LIBS=${MANAPICORE_DEPENDENCY_FETCH_SHARED}
                        BUILD_BYPRODUCTS "${ZLIB_LIBRARIES}"
                )
                set(MANAPICORE_ZLIB_DEPENDENCY_FETCH ON)
            else ()
                set(MANAPICORE_ZLIB_DEPENDENCY OFF)
            endif ()
        endif ()
    endif ()

    if (MANAPICORE_OPENSSL_DEPENDENCY)
        pkg_check_modules(OPENSSL openssl)
        set(MANAPICORE_OPENSSL_DEPENDENCY_FETCH OFF)
        if (NOT OPENSSL_FOUND OR MANAPICORE_OPENSSL_DEPENDENCY_FETCH_ONLY)
            if (MANAPICORE_DEPENDENCY_FETCH)
                set(MANAPICORE_OPENSSL_INSTALL_DIR ${MANAPICORE_DEPS_PREFIX}/${CMAKE_INSTALL_LIBDIR}/openssl)


                if (MANAPICORE_DEPENDENCY_FETCH_SHARED)
                    set(MANAPICORE_OPENSSL_LIBNAME1 "${CMAKE_SHARED_LIBRARY_PREFIX}crypto${CMAKE_SHARED_LIBRARY_SUFFIX}")
                    set(MANAPICORE_OPENSSL_LIBNAME2 "${CMAKE_SHARED_LIBRARY_PREFIX}ssl${CMAKE_SHARED_LIBRARY_SUFFIX}")
                else ()
                    set(MANAPICORE_OPENSSL_LIBNAME1 "${CMAKE_STATIC_LIBRARY_PREFIX}crypto${CMAKE_STATIC_LIBRARY_SUFFIX}")
                    set(MANAPICORE_OPENSSL_LIBNAME2 "${CMAKE_STATIC_LIBRARY_PREFIX}ssl${CMAKE_STATIC_LIBRARY_SUFFIX}")
                endif ()

                if (MANAPICORE_DEPENDENCY_FETCH_OUTPUT)
                    set(OPENSSL_LIBRARIES "${MANAPICORE_DEPENDENCY_FETCH_OUTPUT}/openssl/${MANAPICORE_OPENSSL_LIBNAME1};${MANAPICORE_DEPENDENCY_FETCH_OUTPUT}/openssl/${MANAPICORE_OPENSSL_LIBNAME2}")
                else ()
                    set(OPENSSL_LIBRARIES "${MANAPICORE_OPENSSL_INSTALL_DIR}/lib64/${MANAPICORE_OPENSSL_LIBNAME1};${MANAPICORE_OPENSSL_INSTALL_DIR}/lib64/${MANAPICORE_OPENSSL_LIBNAME2}")
                endif ()

                set(OPENSSL_INCLUDE_DIRS $<BUILD_INTERFACE:${MANAPICORE_OPENSSL_INSTALL_DIR}/include>)
                set(OPENSSL_FOUND ON)

                ExternalProject_Add(
                        openssl
                        PREFIX "${MANAPICORE_DEPS_PREFIX}"
                        DOWNLOAD_NAME openssl.tar.gz
                        URL https://github.com/openssl/openssl/archive/refs/tags/openssl-3.5.2.zip
                        URL_HASH SHA256=ea744bf784bdc3554284f6dc82d40e82cb89dd86c737151b2890289b6624c180
                        USES_TERMINAL_DOWNLOAD TRUE
                        CONFIGURE_COMMAND
                        ${MANAPICORE_DEPS_PREFIX}/src/openssl/config
                        --prefix=${MANAPICORE_OPENSSL_INSTALL_DIR}
                        --openssldir=${MANAPICORE_OPENSSL_INSTALL_DIR}
                        BUILD_COMMAND make
                        INSTALL_COMMAND make install
                        INSTALL_DIR ${MANAPICORE_OPENSSL_INSTALL_DIR}
                        BUILD_BYPRODUCTS "${OPENSSL_LIBRARIES}"
                )

                set(MANAPICORE_OPENSSL_DEPENDENCY_FETCH ON)
            else ()
                set(MANAPICORE_OPENSSL_DEPENDENCY OFF)
            endif ()
        endif ()
    endif ()

    if (MANAPICORE_WOLFSSL_DEPENDENCY)
        pkg_check_modules(WOLFSSL wolfssl)

        set(MANAPICORE_WOLFSSL_DEPENDENCY_FETCH OFF)
        if (NOT WOLFSSL_FOUND OR MANAPICORE_WOLFSSL_DEPENDENCY_FETCH_ONLY)
            if (MANAPICORE_DEPENDENCY_FETCH)
                set(MANAPICORE_WOLFSSL_INSTALL_DIR ${MANAPICORE_DEPS_PREFIX}/${CMAKE_INSTALL_LIBDIR}/wolfssl)

                if (MANAPICORE_DEPENDENCY_FETCH_SHARED)
                    set(MANAPICORE_WOLFSSL_LIBNAME "${CMAKE_SHARED_LIBRARY_PREFIX}wolfssl${CMAKE_SHARED_LIBRARY_SUFFIX}")
                else ()
                    set(MANAPICORE_WOLFSSL_LIBNAME "${CMAKE_STATIC_LIBRARY_PREFIX}wolfssl${CMAKE_STATIC_LIBRARY_SUFFIX}")
                endif ()

                if (MANAPICORE_DEPENDENCY_FETCH_OUTPUT)
                    set(WOLFSSL_LIBRARIES "${MANAPICORE_DEPENDENCY_FETCH_OUTPUT}/wolfssl/${MANAPICORE_WOLFSSL_LIBNAME}")
                else ()
                    set(WOLFSSL_LIBRARIES "${MANAPICORE_WOLFSSL_INSTALL_DIR}/${CMAKE_INSTALL_LIBDIR}/${MANAPICORE_WOLFSSL_LIBNAME}")
                endif ()

                set(WOLFSSL_INCLUDE_DIRS $<BUILD_INTERFACE:${MANAPICORE_WOLFSSL_INSTALL_DIR}/include>)
                set(WOLFSSL_FOUND ON)

                ExternalProject_Add(
                        wolfssl
                        PREFIX "${MANAPICORE_DEPS_PREFIX}"
                        DOWNLOAD_NAME wolfssl-v5.9.6-stable.tar.gz
                        URL https://github.com/wolfSSL/wolfssl/archive/refs/tags/v5.9.6-stable.tar.gz
                        URL_HASH SHA256=e22c032dd03c637f27907b56284d5f17cd3d811ec149fe25cefc6909179a56a2
                        USES_TERMINAL_DOWNLOAD TRUE
                        CMAKE_ARGS
                        -DBUILD_SHARED_LIBS=${MANAPICORE_DEPENDENCY_FETCH_SHARED}
                        -DCMAKE_INSTALL_PREFIX:PATH=${MANAPICORE_WOLFSSL_INSTALL_DIR}
                        -DCMAKE_INSTALL_LIBDIR=${CMAKE_INSTALL_LIBDIR}
                        -DBUILD_SHARED_LIBS=${MANAPICORE_DEPENDENCY_FETCH_SHARED}

                        -DWOLFSSL_CURL=ON
                        -DWOLFSSL_TLS13=ON
                        -DWOLFSSL_ALPN=ON

                        -DWOLFSSL_EXAMPLES=OFF
                        -DWOLFSSL_CRYPT_TESTS=OFF
                        BUILD_BYPRODUCTS "${WOLFSSL_LIBRARIES}"
                )

                set(MANAPICORE_WOLFSSL_DEPENDENCY_FETCH ON)
            else ()
                set(MANAPICORE_WOLFSSL_DEPENDENCY OFF)
            endif ()
        endif ()
    endif ()

    if (MANAPICORE_TQUIC_DEPENDENCY)
        pkg_check_modules(TQUIC tquic)
        if (NOT TQUIC_FOUND)
            set(MANAPICORE_TQUIC_DEPENDENCY OFF)
        endif ()
    endif ()

    if (MANAPICORE_QUICHE_DEPENDENCY)
        pkg_check_modules(QUICHE quiche)
        if (NOT QUICHE_FOUND)
            include(./cmake/FindQuiche.cmake)
            if (NOT QUICHE_FOUND)
                set(MANAPICORE_QUICHE_DEPENDENCY OFF)
            endif()
        endif ()
    endif ()

    if (MANAPICORE_MSQUIC_DEPENDENCY)
        include(./cmake/FindMsQuic.cmake)
        if (NOT MSQUIC_FOUND)
            set(MANAPICORE_MSQUIC_DEPENDENCY OFF)
        endif ()
    endif ()

    if (MANAPICORE_BROTLI_DEPENDENCY)
        include(./cmake/FindBrotli.cmake)
                message(STATUS "BROTLI_FOUND=${BROTLI_FOUND}")

        set(MANAPICORE_BROTLI_DEPENDENCY_FETCH OFF)
        if (NOT BROTLI_FOUND OR MANAPICORE_BROTLI_DEPENDENCY_FETCH_ONLY)
            if (MANAPICORE_DEPENDENCY_FETCH)
                set(MANAPICORE_BROTLI_INSTALL_DIR ${MANAPICORE_DEPS_PREFIX}/${CMAKE_INSTALL_LIBDIR}/brotli)

                if (MANAPICORE_DEPENDENCY_FETCH_SHARED AND NOT WIN32)
                    set(_brotli_common "${CMAKE_SHARED_LIBRARY_PREFIX}brotlicommon${CMAKE_SHARED_LIBRARY_SUFFIX}")
                    set(_brotli_dec    "${CMAKE_SHARED_LIBRARY_PREFIX}brotlidec${CMAKE_SHARED_LIBRARY_SUFFIX}")
                    set(_brotli_enc    "${CMAKE_SHARED_LIBRARY_PREFIX}brotlienc${CMAKE_SHARED_LIBRARY_SUFFIX}")
                else ()
                    set(_brotli_common "${CMAKE_STATIC_LIBRARY_PREFIX}brotlicommon${CMAKE_STATIC_LIBRARY_SUFFIX}")
                    set(_brotli_dec    "${CMAKE_STATIC_LIBRARY_PREFIX}brotlidec${CMAKE_STATIC_LIBRARY_SUFFIX}")
                    set(_brotli_enc    "${CMAKE_STATIC_LIBRARY_PREFIX}brotlienc${CMAKE_STATIC_LIBRARY_SUFFIX}")
                endif ()

                if (MANAPICORE_DEPENDENCY_FETCH_OUTPUT)
                    set(_brotli_libdir "${MANAPICORE_DEPENDENCY_FETCH_OUTPUT}/brotli")
                else ()
                    set(_brotli_libdir "${MANAPICORE_BROTLI_INSTALL_DIR}/${CMAKE_INSTALL_LIBDIR}")
                endif ()

                set(BROTLI_LIBRARIES
                        "${_brotli_libdir}/${_brotli_dec}"
                        "${_brotli_libdir}/${_brotli_enc}"
                        "${_brotli_libdir}/${_brotli_common}"
                )

                set(_brotli_byproducts ${BROTLI_LIBRARIES})
                if (MANAPICORE_DEPENDENCY_FETCH_SHARED AND WIN32)
                    list(APPEND _brotli_byproducts
                            "${MANAPICORE_BROTLI_INSTALL_DIR}/bin/brotlicommon.dll"
                            "${MANAPICORE_BROTLI_INSTALL_DIR}/bin/brotlidec.dll"
                            "${MANAPICORE_BROTLI_INSTALL_DIR}/bin/brotlienc.dll"
                    )
                endif ()

                set(BROTLI_FOUND ON)
                set(BROTLI_INCLUDE_DIRS $<BUILD_INTERFACE:${MANAPICORE_BROTLI_INSTALL_DIR}/include>)

                ExternalProject_Add(
                        brotli
                        PREFIX "${MANAPICORE_DEPS_PREFIX}"
                        DOWNLOAD_NAME "brotli-v1.2.1.zip"
                        URL "https://github.com/google/brotli/archive/refs/tags/v1.2.1.zip"
                        URL_HASH SHA256=ca87a5987470399c36752c7468c45df5e3004720625c8f808fe81a32783d8b5b
                        CMAKE_ARGS
                        -DCMAKE_INSTALL_PREFIX:PATH=${MANAPICORE_BROTLI_INSTALL_DIR}
                        -DBUILD_SHARED_LIBS=${MANAPICORE_DEPENDENCY_FETCH_SHARED}
                        -DBROTLI_DISABLE_TESTS=ON
                        -DBROTLI_BUILD_TOOLS=OFF
                        BUILD_BYPRODUCTS ${_brotli_byproducts}
                )
                set(MANAPICORE_BROTLI_DEPENDENCY_FETCH ON)
            else ()
                set(MANAPICORE_BROTLI_DEPENDENCY OFF)
            endif ()
        endif ()
    endif ()

    if (MANAPICORE_ZSTD_DEPENDENCY)
        include(./cmake/FindZSTD.cmake)
        set(MANAPICORE_ZSTD_DEPENDENCY_FETCH OFF)

        if (NOT ZSTD_FOUND OR MANAPICORE_ZSTD_DEPENDENCY_FETCH_ONLY)
            if (MANAPICORE_DEPENDENCY_FETCH)
                set(MANAPICORE_ZSTD_INSTALL_DIR ${MANAPICORE_DEPS_PREFIX}/${CMAKE_INSTALL_LIBDIR}/zstd)
                if (MANAPICORE_DEPENDENCY_FETCH_SHARED)
                    set(_zstd_build_shared ON)
                    set(_zstd_build_static OFF)
                    if (WIN32)
                        set(_zstd_libname "zstd.lib")
                        set(_zstd_runtime  "zstd.dll")
                    elseif (APPLE)
                        set(_zstd_libname "libzstd.dylib")
                    else ()
                        set(_zstd_libname "libzstd.so")
                    endif ()
                else ()
                    set(_zstd_build_shared OFF)
                    set(_zstd_build_static ON)
                    if (WIN32)
                        set(_zstd_libname "zstd_static.lib")
                    else ()
                        set(_zstd_libname "libzstd.a")
                    endif ()
                endif ()

                if (MANAPICORE_DEPENDENCY_FETCH_OUTPUT)
                    set(ZSTD_LIBRARIES "${MANAPICORE_DEPENDENCY_FETCH_OUTPUT}/zstd/${_zstd_libname}")
                else ()
                    set(ZSTD_LIBRARIES "${MANAPICORE_ZSTD_INSTALL_DIR}/${CMAKE_INSTALL_LIBDIR}/${_zstd_libname}")
                endif ()

                set(ZSTD_FOUND ON)
                set(ZSTD_INCLUDE_DIRS $<BUILD_INTERFACE:${MANAPICORE_ZSTD_INSTALL_DIR}/include>)

                ExternalProject_Add(
                        zstd
                        PREFIX "${MANAPICORE_DEPS_PREFIX}"
                        DOWNLOAD_NAME "zstd-v1.6.0.zip"
                        URL "https://github.com/meta/zstd/archive/refs/tags/v1.6.0.zip"
                        URL_HASH SHA256=0294cd016b19b32f063fea37fac182083ebcc3d0c92229afe968b1b646588e79
                        CMAKE_ARGS
                        -DCMAKE_INSTALL_PREFIX:PATH=${MANAPICORE_ZSTD_INSTALL_DIR}
                        -DZSTD_BUILD_SHARED=${_zstd_build_shared}
                        -DZSTD_BUILD_STATIC=${_zstd_build_static}
                        -DZSTD_BUILD_PROGRAMS=OFF
                        -DZSTD_BUILD_TESTS=OFF
                        BUILD_BYPRODUCTS "${ZSTD_LIBRARIES}"
                )
                set(MANAPICORE_ZSTD_DEPENDENCY_FETCH ON)
            else ()
                set(MANAPICORE_ZSTD_DEPENDENCY OFF)
            endif ()
        endif ()
    endif ()

    if (MANAPICORE_CPPTRACE_DEPENDENCY)
        include(./cmake/FindCppTrace.cmake)
        if (NOT CPPTRACE_FOUND)
            set(MANAPICORE_CPPTRACE_DEPENDENCY OFF)
        endif ()
    endif ()

    if (MANAPICORE_NGHTTP2_DEPENDENCY)
        if (MANAPICORE_NGHTTP2_SYSTEM_DISABLE)
            set(LIBNGHTTP2_FOUND OFF)
        else ()
            include(./cmake/FindLibNgHttp2.cmake)
        endif ()
        # set(LIBNGHTTP2_FOUND OFF)
        set(MANAPICORE_NGHTTP2_DEPENDENCY_FETCH OFF)
        if (NOT LIBNGHTTP2_FOUND OR MANAPICORE_NGHTTP2_DEPENDENCY_FETCH_ONLY)
            if (MANAPICORE_DEPENDENCY_FETCH)
                if (MANAPICORE_DEPENDENCY_FETCH_SHARED)
                    set(MANAPICORE_LIBNGHTTP2_LIBNAME "${CMAKE_SHARED_LIBRARY_PREFIX}nghttp2${CMAKE_SHARED_LIBRARY_SUFFIX}")
                else ()
                    set(MANAPICORE_LIBNGHTTP2_LIBNAME "${CMAKE_STATIC_LIBRARY_PREFIX}nghttp2${CMAKE_STATIC_LIBRARY_SUFFIX}")
                endif ()

                set(MANAPICORE_LIBNGHTTP2_INSTALL_DIR ${MANAPICORE_DEPS_PREFIX}/${CMAKE_INSTALL_LIBDIR}/libnghttp2)

                if (MANAPICORE_DEPENDENCY_FETCH_OUTPUT)
                    set(LIBNGHTTP2_LIBRARIES "${MANAPICORE_DEPENDENCY_FETCH_OUTPUT}/nghttp2/${MANAPICORE_LIBNGHTTP2_LIBNAME}")
                else ()
                    set(LIBNGHTTP2_LIBRARIES "${MANAPICORE_LIBNGHTTP2_INSTALL_DIR}/${CMAKE_INSTALL_LIBDIR}/${MANAPICORE_LIBNGHTTP2_LIBNAME}")
                endif ()

                set(LIBNGHTTP2_INCLUDE_DIRS $<BUILD_INTERFACE:${MANAPICORE_LIBNGHTTP2_INSTALL_DIR}/include>)
                set(LIBNGHTTP2_FOUND ON)

                ExternalProject_Add(
                        libnghttp2
                        PREFIX "${MANAPICORE_DEPS_PREFIX}"
                        URL "https://github.com/nghttp2/nghttp2/archive/refs/tags/v1.72.0.tar.gz"
                        URL_HASH SHA256=0c26590f19f5f152fc05e67eef1d9bae41ffb334d813b8fbd0cb88c30178a4c5
                        DOWNLOAD_NAME "nghttp2-v1.72.0.tar.gz"
                        CMAKE_ARGS
                        -DCMAKE_INSTALL_PREFIX:PATH=${MANAPICORE_LIBNGHTTP2_INSTALL_DIR}
                        -DBUILD_SHARED_LIBS=${MANAPICORE_DEPENDENCY_FETCH_SHARED}
                        -DBUILD_STATIC_LIBS=$<NOT:$<BOOL:${MANAPICORE_DEPENDENCY_FETCH_SHARED}>>
                        -DENABLE_APP=OFF
                        -DENABLE_EXAMPLES=OFF
                        -DENABLE_HPACK_TOOLS=OFF
                        -DBUILD_TESTING=OFF
                        BUILD_BYPRODUCTS "${LIBNGHTTP2_LIBRARIES}"
                )
                set(MANAPICORE_NGHTTP2_DEPENDENCY_FETCH ON)
            else ()
                set(MANAPICORE_NGHTTP2_DEPENDENCY OFF)
            endif ()
        endif ()
    endif ()

    if (MANAPICORE_CURL_DEPENDENCY)
        if (MANAPICORE_CURL_SYSTEM_DISABLE)
            set(CURL_FOUND OFF)
        else ()
            pkg_check_modules(CURL libcurl)
        endif ()
        set(MANAPICORE_CURL_DEPENDENCY_FETCH OFF)
        # set(CURL_FOUND OFF)
        if (NOT CURL_FOUND OR MANAPICORE_CURL_DEPENDENCY_FETCH_ONLY)
            if (MANAPICORE_DEPENDENCY_FETCH)
                set(MANAPICORE_CURL_INSTALL_DIR ${MANAPICORE_DEPS_PREFIX}/${CMAKE_INSTALL_LIBDIR}/curl)
                set(MANAPICORE_CURL_DEBUG_SUFFIX "")
                if (CMAKE_BUILD_TYPE STREQUAL "Debug" AND WIN32)
                    set(MANAPICORE_CURL_DEBUG_SUFFIX "-d")
                endif()

                set(MANAPICORE_CURL_SHARED_LIBRARY_PREFIX "${CMAKE_SHARED_LIBRARY_PREFIX}")
                set(MANAPICORE_CURL_STATIC_LIBRARY_PREFIX "${CMAKE_STATIC_LIBRARY_PREFIX}")

                if (WIN32)
                    set(MANAPICORE_CURL_SHARED_LIBRARY_PREFIX "lib")
                    set(MANAPICORE_CURL_STATIC_LIBRARY_PREFIX "lib")
                endif()

                if (MANAPICORE_DEPENDENCY_FETCH_SHARED)
                    set(MANAPICORE_CURL_LIBNAME "${MANAPICORE_CURL_SHARED_LIBRARY_PREFIX}curl${MANAPICORE_CURL_DEBUG_SUFFIX}${CMAKE_SHARED_LIBRARY_SUFFIX}")
                else ()
                    set(MANAPICORE_CURL_LIBNAME "${MANAPICORE_CURL_STATIC_LIBRARY_PREFIX}curl${MANAPICORE_CURL_DEBUG_SUFFIX}${CMAKE_STATIC_LIBRARY_SUFFIX}")
                    # a static libcurl: curl.h must not declare dllimport
                    set(MANAPICORE_CURL_STATIC ON)
                endif ()

                if (MANAPICORE_DEPENDENCY_FETCH_OUTPUT)
                    set(CURL_LIBRARIES "${MANAPICORE_DEPENDENCY_FETCH_OUTPUT}/curl/${MANAPICORE_CURL_LIBNAME}")
                else ()
                    set(CURL_LIBRARIES "${MANAPICORE_CURL_INSTALL_DIR}/${CMAKE_INSTALL_LIBDIR}/${MANAPICORE_CURL_LIBNAME}")
                endif ()

                set(CURL_INCLUDE_DIRS $<BUILD_INTERFACE:${MANAPICORE_CURL_INSTALL_DIR}/include>)
                set(CURL_FOUND ON)
                set(CURL_EXTRA_CMAKE_ARGS)

                if ("minimum" IN_LIST MANAPICORE_CURL_DEPENDENCY_FETCH_BUILD)
                    list(APPEND CURL_EXTRA_CMAKE_ARGS
                            -DBUILD_CURL_EXE=OFF
                            -DBUILD_TESTING=OFF
                            -DBUILD_LIBCURL_DOCS=OFF
                            -DBUILD_MISC_DOCS=OFF
                            -DENABLE_CURL_MANUAL=OFF

                            # Только HTTP и HTTPS (отключает FTP, SFTP, SMTP, POP3, IMAP, TELNET, TFTP, GOPHER, RTSP, MQTT, DICT, SMB, FILE)
                            -DHTTP_ONLY=ON
                            -DCURL_DISABLE_LDAP=ON
                            -DCURL_DISABLE_LDAPS=ON
                            -DCURL_DISABLE_WEBSOCKETS=ON

                            # Отключаем все сжатия
                            -DCURL_BROTLI=OFF
                            -DCURL_ZSTD=OFF
                            -DCURL_ZLIB=OFF

                            # Отключаем IDN, PSL и прочие сетевые/парсинговые библиотеки
                            -DCURL_USE_LIBPSL=OFF
                            -DUSE_LIBIDN2=OFF
                            -DUSE_APPLE_IDN=OFF
                            -DUSE_WIN32_IDN=OFF
                            -DCURL_USE_LIBSSH2=OFF
                            -DCURL_USE_LIBSSH=OFF
                            -DUSE_LIBRTMP=OFF
                            -DUSE_LIBUV=OFF
                            -DENABLE_ARES=OFF

                            # Отключаем системную аутентификацию и прокси-библиотеки (Kerberos, GSSAPI, NTLM, SASL)
                            -DCURL_USE_GSASL=OFF
                            -DCURL_USE_GSSAPI=OFF
                            -DCURL_DISABLE_NTLM=ON
                            -DCURL_DISABLE_NEGOTIATE_AUTH=ON
                            -DCURL_DISABLE_KERBEROS_AUTH=ON
                            -DCURL_DISABLE_AWS=ON

                            # Отключаем HTTP/2 и HTTP/3 (затем включаются вашими флагами ниже)
                            -DUSE_NGHTTP2=OFF
                            -DUSE_NGHTTP3=OFF
                            -DUSE_NGTCP2=OFF
                            -DUSE_QUICHE=OFF
                            -DUSE_MSH3=OFF

                            # Отключаем все TLS-бэкенды (затем нужный включается вашими флагами ниже)
                            -DCURL_USE_OPENSSL=OFF
                            -DCURL_USE_WOLFSSL=OFF
                            -DCURL_USE_MBEDTLS=OFF
                            -DCURL_USE_GNUTLS=OFF
                            -DCURL_USE_RUSTLS=OFF
                            -DCURL_USE_BEARSSL=OFF
                            -DCURL_USE_SECTRANSP=OFF
                            -DCURL_USE_SCHANNEL=OFF

                    )
                endif()

                set(CURL_EXTRA_DEPS_NGHTTP2 OFF)
                set(CURL_EXTRA_DEPS_WOLFSSL OFF)
                set(CURL_EXTRA_DEPS_ZLIB OFF)
                set(CURL_EXTRA_DEPS_ZSTD OFF)
                set(CURL_EXTRA_DEPS_BROTLI OFF)

                if ("nghttp2" IN_LIST MANAPICORE_CURL_DEPENDENCY_FETCH_BUILD)
                    list(APPEND CURL_EXTRA_CMAKE_ARGS -DUSE_NGHTTP2=ON)

                    if (LIBNGHTTP2_FOUND)
                        if (MANAPICORE_NGHTTP2_DEPENDENCY_FETCH)
                            set(CURL_EXTRA_DEPS_NGHTTP2 ON)
                        endif()

                        list(APPEND CURL_EXTRA_CMAKE_ARGS
                                -DNGHTTP2_LIBRARY=${LIBNGHTTP2_LIBRARIES}
                                -DNGHTTP2_INCLUDE_DIR=${MANAPICORE_LIBNGHTTP2_INSTALL_DIR}/include
                        )
                    endif()
                endif()

                if ("wolfssl" IN_LIST MANAPICORE_CURL_DEPENDENCY_FETCH_BUILD)
                    list(APPEND CURL_EXTRA_CMAKE_ARGS
                            -DCURL_USE_OPENSSL=OFF
                            -DCURL_USE_WOLFSSL=ON
                    )

                    if (WOLFSSL_FOUND)
                        if (MANAPICORE_WOLFSSL_DEPENDENCY_FETCH)
                            set(CURL_EXTRA_DEPS_WOLFSSL ON)
                        endif()

                        list(APPEND CURL_EXTRA_CMAKE_ARGS
                                -DWOLFSSL_LIBRARY=${WOLFSSL_LIBRARIES}
                                -DWOLFSSL_INCLUDE_DIR=${MANAPICORE_WOLFSSL_INSTALL_DIR}/include
                        )
                    endif()
                endif()

                if ("zlib" IN_LIST MANAPICORE_CURL_DEPENDENCY_FETCH_BUILD)
                    list(APPEND CURL_EXTRA_CMAKE_ARGS
                            -DCURL_ZLIB=ON
                    )

                    if (ZLIB_FOUND)
                        if (MANAPICORE_ZLIB_DEPENDENCY_FETCH)
                            set(CURL_EXTRA_DEPS_ZLIB ON)
                        endif()

                        list(APPEND CURL_EXTRA_CMAKE_ARGS
                                -DZLIB_LIBRARY=${ZLIB_LIBRARIES}
                                -DZLIB_INCLUDE_DIR=${MANAPICORE_ZLIB_INSTALL_DIR}/include
                        )
                    endif()
                endif()

                # --- ZSTD ---
                if ("zstd" IN_LIST MANAPICORE_CURL_DEPENDENCY_FETCH_BUILD)
                    list(APPEND CURL_EXTRA_CMAKE_ARGS
                            -DCURL_ZSTD=ON
                    )

                    if (ZSTD_FOUND)
                        if (MANAPICORE_ZSTD_DEPENDENCY_FETCH)
                            set(CURL_EXTRA_DEPS_ZSTD ON)
                        endif()

                        list(APPEND CURL_EXTRA_CMAKE_ARGS
                                -DZSTD_LIBRARY=${ZSTD_LIBRARIES}
                                -DZSTD_INCLUDE_DIR=${MANAPICORE_ZSTD_INSTALL_DIR}/include
                        )
                    endif()
                endif()

                if ("brotli" IN_LIST MANAPICORE_CURL_DEPENDENCY_FETCH_BUILD)
                    list(APPEND CURL_EXTRA_CMAKE_ARGS
                            -DCURL_BROTLI=ON
                    )

                    if (BROTLI_FOUND)
                        if (MANAPICORE_BROTLI_DEPENDENCY_FETCH)
                            set(CURL_EXTRA_DEPS_BROTLI ON)
                        endif()

                        # --- Извлекаем пути по ключевому слову из BROTLI_LIBRARIES ---
                        set(_brotli_common_lib "")
                        set(_brotli_dec_lib    "")

                        foreach (_lib IN LISTS BROTLI_LIBRARIES)
                            get_filename_component(_name "${_lib}" NAME)
                            string(TOLOWER "${_name}" _name_lc)

                            if (_name_lc MATCHES "brotlicommon")
                                set(_brotli_common_lib "${_lib}")
                            elseif (_name_lc MATCHES "brotlidec")
                                set(_brotli_dec_lib "${_lib}")
                            endif ()
                        endforeach ()

                        # --- Проверка, что нашли всё необходимое ---
                        if (NOT _brotli_common_lib)
                            message(FATAL_ERROR
                                    "Brotli: brotlicommon не найдена в BROTLI_LIBRARIES=${BROTLI_LIBRARIES}")
                        endif ()
                        if (NOT _brotli_dec_lib)
                            message(FATAL_ERROR
                                    "Brotli: brotlidec не найдена в BROTLI_LIBRARIES=${BROTLI_LIBRARIES}")
                        endif ()

                        # --- Include-каталог: берём из find-результата, если он есть ---
                        if (BROTLI_INCLUDE_DIR)
                            set(_brotli_inc "${BROTLI_INCLUDE_DIR}")
                        elseif (BROTLI_INCLUDE_DIRS)
                            list(GET BROTLI_INCLUDE_DIRS 0 _brotli_inc)
                        elseif (MANAPICORE_BROTLI_INSTALL_DIR)
                            set(_brotli_inc "${MANAPICORE_BROTLI_INSTALL_DIR}/include")
                        else ()
                            message(FATAL_ERROR "Brotli: не удалось определить include-каталог")
                        endif ()

                        list(APPEND CURL_EXTRA_CMAKE_ARGS
                                -DBROTLI_INCLUDE_DIR=${_brotli_inc}
                                -DBROTLICOMMON_LIBRARY=${_brotli_common_lib}
                                -DBROTLIDEC_LIBRARY=${_brotli_dec_lib}
                        )

                        unset(_brotli_common_lib)
                        unset(_brotli_dec_lib)
                        unset(_brotli_inc)
                    endif()
                endif()
                message(STATUS "MANAPICORE_CURL_DEPENDENCY_FETCH_BUILD=${MANAPICORE_CURL_DEPENDENCY_FETCH_BUILD} CURL_EXTRA_CMAKE_ARGS=${CURL_EXTRA_CMAKE_ARGS}")
                ExternalProject_Add(
                        curl
                        PREFIX "${MANAPICORE_DEPS_PREFIX}"
                        URL "https://github.com/curl/curl/archive/refs/tags/curl-8_24_0.tar.gz"
                        URL_HASH SHA256=889729e3d720d3d50aecc11a7f28ad9a84d7eb32fa548e78f212640ac47f4932
                        DOWNLOAD_NAME "curl-8_24_0.tar.gz"
                        CMAKE_ARGS
                        -DCMAKE_INSTALL_PREFIX:PATH=${MANAPICORE_CURL_INSTALL_DIR}
                        -DBUILD_SHARED_LIBS=${MANAPICORE_DEPENDENCY_FETCH_SHARED}
                        -DBUILD_STATIC_LIBS=${MANAPICORE_DEPENDENCY_FETCH_SHARED}
                        -DNGHTTP2_USE_STATIC_LIBS=${MANAPICORE_CURL_STATIC}
                        -DNGHTTP2_CFLAGS="-DNGHTTP2_STATICLIB"
                        ${CURL_EXTRA_CMAKE_ARGS}
                        BUILD_BYPRODUCTS "${CURL_LIBRARIES}"
                )

                if (CURL_EXTRA_DEPS_NGHTTP2)
                    add_dependencies(curl libnghttp2)
                endif()

                if (CURL_EXTRA_DEPS_WOLFSSL)
                    add_dependencies(curl wolfssl)
                endif()

                if (CURL_EXTRA_DEPS_BROTLI)
                    add_dependencies(curl brotli)
                endif()

                if (CURL_EXTRA_DEPS_ZSTD)
                    add_dependencies(curl zstd)
                endif()

                if (CURL_EXTRA_DEPS_ZLIB)
                    add_dependencies(curl zlib)
                endif()

                set(MANAPICORE_CURL_DEPENDENCY_FETCH ON)
            else ()
                set(MANAPICORE_CURL_DEPENDENCY OFF)
            endif ()
        endif ()
    endif ()
endif ()

include(CheckLibraryExists)

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/preprocess/ManapiParams.hpp" TEXT)
string(REPLACE "{{ VAR_MANAPICORE_NAME }}" "\"manapicore\"" TEXT "${TEXT}")
string(REPLACE "{{ VAR_MANAPICORE_VERSION }}" "\"${CMAKE_PROJECT_VERSION}\"" TEXT "${TEXT}")
string(REPLACE "{{ VAR_MANAPICORE_JSON_DEBUG }}" $<BOOL:${MANAPICORE_JSON_DEBUG}> TEXT "${TEXT}")
string(REPLACE "{{ VAR_MANAPICORE_OPENSSL_DEPENDENCY }}" $<BOOL:${MANAPICORE_OPENSSL_DEPENDENCY}> TEXT "${TEXT}")
string(REPLACE "{{ VAR_MANAPICORE_WOLFSSL_DEPENDENCY }}" $<BOOL:${MANAPICORE_WOLFSSL_DEPENDENCY}> TEXT "${TEXT}")
string(REPLACE "{{ VAR_MANAPICORE_QUICHE_DEPENDENCY }}" $<BOOL:${MANAPICORE_QUICHE_DEPENDENCY}> TEXT "${TEXT}")
string(REPLACE "{{ VAR_MANAPICORE_TQUIC_DEPENDENCY }}" $<BOOL:${MANAPICORE_TQUIC_DEPENDENCY}> TEXT "${TEXT}")
string(REPLACE "{{ VAR_MANAPICORE_ZLIB_DEPENDENCY }}" $<BOOL:${MANAPICORE_ZLIB_DEPENDENCY}> TEXT "${TEXT}")
string(REPLACE "{{ VAR_MANAPICORE_CURL_DEPENDENCY }}" $<BOOL:${MANAPICORE_CURL_DEPENDENCY}> TEXT "${TEXT}")
string(REPLACE "{{ VAR_MANAPICORE_GMP_DEPENDENCY }}" $<BOOL:${MANAPICORE_GMP_DEPENDENCY}> TEXT "${TEXT}")
string(REPLACE "{{ VAR_MANAPICORE_MSQUIC_DEPENDENCY }}" $<BOOL:${MANAPICORE_MSQUIC_DEPENDENCY}> TEXT "${TEXT}")
string(REPLACE "{{ VAR_MANAPICORE_WOLFSSL_WITH_ALPN }}" $<BOOL:${MANAPICORE_WOLFSSL_WITH_ALPN}> TEXT "${TEXT}")
string(REPLACE "{{ VAR_MANAPICORE_WOLFSSL_WITH_ALPN }}" $<BOOL:${MANAPICORE_WOLFSSL_WITH_ALPN}> TEXT "${TEXT}")
string(REPLACE "{{ VAR_MANAPICORE_WOLFSSL_WITH_ALPN }}" $<BOOL:${MANAPICORE_WOLFSSL_WITH_ALPN}> TEXT "${TEXT}")
string(REPLACE "{{ VAR_MANAPICORE_BROTLI_DEPENDENCY }}" $<BOOL:${MANAPICORE_BROTLI_DEPENDENCY}> TEXT "${TEXT}")
string(REPLACE "{{ VAR_MANAPICORE_ZSTD_DEPENDENCY }}" $<BOOL:${MANAPICORE_ZSTD_DEPENDENCY}> TEXT "${TEXT}")
string(REPLACE "{{ VAR_MANAPICORE_NGHTTP2_DEPENDENCY }}" $<BOOL:${MANAPICORE_NGHTTP2_DEPENDENCY}> TEXT "${TEXT}")
string(REPLACE "{{ VAR_MANAPICORE_CPPTRACE_DEPENDENCY }}" $<BOOL:${MANAPICORE_CPPTRACE_DEPENDENCY}> TEXT "${TEXT}")
string(REPLACE "{{ VAR_MANAPICORE_STD_BACKTRACE_DEPENDENCY }}" $<BOOL:${MANAPICORE_STD_BACKTRACE_DEPENDENCY}> TEXT "${TEXT}")
string(REPLACE "{{ VAR_MANAPICORE_IS_SHARED }}" $<BOOL:${BUILD_SHARED_LIBS}> TEXT "${TEXT}")
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/include/ManapiParams.hpp" CONTENT "${TEXT}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/include/ManapiParams.hpp")



set(MANAPICORE_HTTP_FILES
        include/manapicore/rt/ManapiThreadPool.hpp
        include/manapicore/ManapiUtils.hpp
        include/manapicore/num/ManapiBigint.hpp
        include/manapicore/io/http/ManapiHttpTypes.hpp
        include/manapicore/fs/ManapiFilesystem.hpp
        include/manapicore/text/ManapiBase64.hpp
        include/manapicore/compress/ManapiCompress.hpp
        include/manapicore/hash/ManapiSHA256.hpp
        include/manapicore/io/ManapiFetch.hpp
        include/manapicore/rt/ManapiTimerPool.hpp
        include/manapicore/json/ManapiJsonMask.hpp
        include/manapicore/ext/ManapiJsonWebTokenTraits.hpp
        include/manapicore/ext/ManapiJsonWebTokenDefaults.hpp
        include/manapicore/encoding/ManapiUnicode.hpp
        include/manapicore/json/ManapiJsonBuilder.hpp
        include/manapicore/rt/ManapiBeforeDelete.hpp
        include/manapicore/io/http/ManapiHttpMime.hpp
        include/manapicore/json/ManapiJson.hpp
        include/manapicore/hash/ManapiHash.hpp
        ${CMAKE_CURRENT_BINARY_DIR}/include/ManapiParams.hpp

        src/rt/ManapiThreadPool.cpp
        src/ManapiUtils.cpp
        src/json/ManapiJson.cpp
        src/num/ManapiBigint.cpp
        src/compress/ManapiCompress.cpp
        src/fs/ManapiFilesystem.cpp
        src/hash/ManapiSHA256.cpp
        src/io/ManapiFetch.cpp
        src/json/ManapiJsonMask.cpp
        include/manapicore/cache/ManapiLRU.hpp
        src/rt/ManapiTimerPool.cpp
        src/encoding/ManapiUnicode.cpp
        src/json/ManapiJsonBuilder.cpp
        src/rt/ManapiBeforeDelete.cpp
        src/io/http/ManapiHttpMime.cpp
        src/io/http/ManapiFormData.cpp
        include/manapicore/io/http/ManapiFormData.hpp
        src/rt/ManapiAsync.cpp
        include/manapicore/rt/ManapiFuture.hpp
        include/manapicore/rt/ManapiMutex.hpp
        include/manapicore/rt/ManapiStopToken.hpp
        include/manapicore/rt/ManapiChain.hpp
        include/manapicore/rt/ManapiTimer.hpp
        include/manapicore/crypto/ManapiCryptoUtils.hpp
        include/manapicore/log/ManapiInitTools.hpp
        include/manapicore/rt/ManapiPromise.hpp
        include/manapicore/encoding/ManapiURL.hpp
        include/manapicore/ManapiErrors.hpp
        src/ManapiErrors.cpp
        include/manapicore/log/ManapiDebug.hpp
        include/manapicore/ManapiTime.hpp
        include/manapicore/text/ManapiString.hpp
        src/text/ManapiString.cpp
        include/manapicore/num/ManapiMath.hpp
        src/num/ManapiMath.cpp
        include/manapicore/io/http/ManapiHttpUtils.hpp
        src/io/http/ManapiHttpUtils.cpp
        include/manapicore/rt/ManapiEventLoop.hpp
        src/rt/ManapiEventLoop.cpp
        include/manapicore/rt/ManapiRuntime.hpp
        src/rt/ManapiContext.cpp
        src/rt/ManapiMutex.cpp
        src/rt/ManapiStopToken.cpp
        include/manapicore/fs/ManapiFileStream.hpp
        src/fs/ManapiFileStream.cpp
        include/manapicore/ext/pq/PostgreClient.hpp
        include/manapicore/rt/ManapiSocket.hpp
        include/manapicore/ext/pq/PostgreResult.hpp
        include/manapicore/ext/pq/PostgreRow.hpp
        include/manapicore/ext/pq/PostgreField.hpp
        include/manapicore/ext/pq/PostgreValue.hpp
        include/manapicore/ext/pq/PostgreValueTypes.hpp
        include/manapicore/ext/pq/PostgreNotification.hpp
        include/manapicore/ext/pq/PostgrePool.hpp
        include/manapicore/ext/pq/PostgreImpl.ipp
        include/manapicore/rt/ManapiParallelRun.hpp
        include/manapicore/io/ManapiFetch2.hpp
        include/manapicore/rt/ManapiTimer.hpp
        src/rt/ManapiTimerObject.cpp
        include/manapicore/mem/ManapiBuffer.hpp
        src/mem/ManapiBuffer.cpp
        include/manapicore/mem/ManapiAllocator.hpp
        src/log/ManapiInitTools.cpp
        include/manapicore/io/http/ManapiFileTransferInfo.hpp
        src/rt/ManapiSocket.cpp
        include/manapicore/rt/ManapiCancelToken.hpp
        src/rt/ManapiCancelToken.cpp
        include/manapicore/io/http/ManapiURLDecodeStream.hpp
        src/io/http/ManapiURLDecodeStream.cpp
        src/io/http/ManapiURLParams.cpp
        include/manapicore/io/http/ManapiURLParams.hpp
        src/io/http/ManapiHttpTypes.cpp
        src/encoding/ManapiURL.cpp
        include/manapicore/ManapiVersions.hpp
        src/log/ManapiLogger.cpp
        include/manapicore/log/ManapiLogger.hpp
        include/manapicore/rt/ManapiEventStructures.hpp
        src/rt/ManapiEventStructures.cpp
        src/detail/ManapiWindows.hpp
        src/crypto/ManapiCryptoUtils.cpp
        src/detail/ManapiHttpStructs.hpp
        src/detail/ManapiDefaultErrors.hpp
        include/manapicore/rt/ManapiProcess.hpp
        src/rt/ManapiProcess.cpp
        include/manapicore/rt/ManapiThreadsMutex.hpp
        src/rt/ManapiThreadsMutex.cpp
        include/manapicore/rt/ManapiEasyCancelToken.hpp
        src/rt/ManapiEasyCancelToken.cpp
        src/mem/ManapiMemoryPool.cpp
        include/manapicore/mem/ManapiSlice.hpp
        src/mem/ManapiSlice.cpp
        src/detail/ManapiJsonMaskUtils.hpp
        src/detail/ManapiDebug.hpp
        include/manapicore/ManapiUtils.hpp
        include/manapicore/io/ManapiDns.hpp
        src/io/ManapiDns.cpp
        src/ManapiTime.cpp
        src/crypto/ManapiBase64.cpp
        src/io/ManapiFetch2.cpp
        src/log/ManapiDebug.cpp
        src/detail/ManapiEventStructuresInternal.hpp
        include/manapicore/ext/ManapiMustache.hpp
        src/detail/ManapiHttpInternal.hpp
        include/manapicore/rt/ManapiFunction.hpp
        include/manapicore/ext/pq/PostgreError.hpp
        src/detail/ManapiEventLoopCurl.hpp
        include/manapicore/rt/ManapiRef.hpp
        include/manapicore/rt/ManapiScopePtr.hpp
        include/manapicore/cache/ManapiTL.hpp
        include/manapicore/json/ManapiJsonInternal.hpp
        src/detail/ManapiAsyncInternal.hpp
        include/manapicore/rt/ManapiChannel.hpp
        src/rt/ManapiChannel.cpp
        src/hash/ManapiHash.cpp
)

set(MANAPICORE_MODULES
#        modules/test.cppm
)

if (MANAPICORE_BUILD_TYPE STREQUAL "exe" OR MANAPICORE_BUILD_TYPE STREQUAL "test")
    # EXE
    message(STATUS "Build type 'exe'")



    if (MANAPICORE_BUILD_TYPE STREQUAL "exe")
        add_executable(${PROJECT_NAME})
    endif ()

    target_compile_definitions(${PROJECT_NAME} PRIVATE MANAPICORE_HTTP_AS_EXECUTABLE)
    target_sources(${PROJECT_NAME} PRIVATE main.cpp impl.cpp ${MANAPICORE_HTTP_FILES} ${PROTO_SRCS} ${PROTO_HDRS})

#    target_sources(${PROJECT_NAME} PUBLIC
#            FILE_SET CXX_MODULES
#            BASE_DIRS ${CMAKE_SOURCE_DIR}/modules
#            FILES ${MANAPICORE_MODULES}
#    )

else ()
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE} -s")
        set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -s")
    endif()
    # LIB
    message(STATUS "Build type 'lib'")

    if (BUILD_SHARED_LIBS)
        add_library(${PROJECT_NAME} SHARED)
    else ()
        add_library(${PROJECT_NAME})
    endif ()

    target_sources(${PROJECT_NAME} PRIVATE ${MANAPICORE_HTTP_FILES})
    target_compile_definitions(${PROJECT_NAME} PRIVATE MANAPICORE_HTTP_AS_LIBRARY)
    set_target_properties(${PROJECT_NAME} PROPERTIES
            VERSION ${PROJECT_VERSION}
            SOVERSION ${PROJECT_VERSION_MAJOR})

#    target_sources(${PROJECT_NAME} PUBLIC
#            FILE_SET CXX_MODULES
#            BASE_DIRS ${CMAKE_SOURCE_DIR}/modules
#            FILES ${MANAPICORE_MODULES}
#    )

    configure_file(${CMAKE_CURRENT_SOURCE_DIR}/cmake/${PROJECT_NAME}.pc.in ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.pc @ONLY)
endif ()

target_compile_options(${PROJECT_NAME} PRIVATE $<$<CXX_COMPILER_ID:GNU>:-fmerge-all-constants>)
# strict code checks
# TODO: enable -Wpessimizing-move (44 hits: NRVO blockers) and -Wmissing-field-initializers in a dedicated cleanup
# NOTE: -Werror / /WX live only in MANAPICORE_STRICT_BUILD (see above),
# by default warnings stay warnings
target_compile_options(${PROJECT_NAME} PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic
            -Wno-pessimizing-move -Wno-ignored-qualifiers -Wno-missing-field-initializers
            -Wno-error=unused-parameter>
        $<$<CXX_COMPILER_ID:MSVC>:/W4>)
#target_compile_options(${PROJECT_NAME} PRIVATE $<$<CXX_COMPILER_ID:GNU>:-fmodules>)
#target_compile_options(${PROJECT_NAME} PRIVATE $<$<CXX_COMPILER_ID:GNU>:-fmodules-ts>)
set_target_properties(${PROJECT_NAME} PROPERTIES UNITY_BUILD ${MANAPICORE_UNITY_BUILD})
target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_23)

include(GenerateExportHeader)

if (MANAPICORE_BUILD_TYPE STREQUAL "lib")
    generate_export_header(${PROJECT_NAME} EXPORT_FILE_NAME ./include/ManapiExport.hpp)
endif ()

set_target_properties(${PROJECT_NAME} PROPERTIES VERSION ${PROJECT_VERSION})

if (DEFINED QUICHE_VERSION)
    target_compile_definitions(${PROJECT_NAME} PRIVATE MANAPICORE_QUICHE_VERSION="${QUICHE_VERSION}")
    message(STATUS "QUICHE_VERSION=${QUICHE_VERSION}")
endif ()

if (CMAKE_BUILD_TYPE STREQUAL "Debug")
    message(STATUS "Build type: Debug")
    target_compile_definitions(${PROJECT_NAME} PRIVATE MANAPICORE_HTTP_BUILD_DEBUG)
endif ()


if (MANAPICORE_DISABLE_TRACE)
    target_compile_definitions(${PROJECT_NAME} PRIVATE MANAPICORE_DISABLE_TRACE)
    target_compile_definitions(${PROJECT_NAME} PRIVATE MANAPICORE_DISABLE_TRACE_HARD)
elseif (MANAPICORE_DISABLE_TRACE_HARD)
    target_compile_definitions(${PROJECT_NAME} PRIVATE MANAPICORE_DISABLE_TRACE_HARD)
endif ()

if (WIN32 AND BUILD_SHARED_LIBS)
    set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
    target_compile_definitions(${PROJECT_NAME} PRIVATE MANAPICORE_BUILD_SHARED_LIBS)
endif()

set(CMAKE_THREAD_PREFER_PTHREAD ON)
set(THREADS_PREFER_PTHREAD_FLAG ON)

find_package(Threads)
target_link_libraries(${PROJECT_NAME} PRIVATE Threads::Threads ${CMAKE_DL_LIBS})

if (MANAPICORE_BUILD_METHOD STREQUAL "conan")
    message(STATUS ${libuv_INCLUDE_DIR})
    if (NOT EXISTS "${CMAKE_BINARY_DIR}/include/manapicore/ext/uv.h")
        file(COPY ${libuv_INCLUDE_DIR}/uv DESTINATION ${CMAKE_BINARY_DIR}/include/manapicore/ext FILES_MATCHING PATTERN "*.h")
        file(COPY ${libuv_INCLUDE_DIR}/uv.h DESTINATION ${CMAKE_BINARY_DIR}/include/manapicore/ext FILES_MATCHING PATTERN "*.h")
        if (NOT EXISTS "${CMAKE_BINARY_DIR}/include/manapicore/ext/uv.h")
            message( FATAL_ERROR "Failed to copy uv.h from ${libuv_INCLUDE_DIR}" )
        endif()
    endif()

    if(TARGET libuv::uv_a)
        target_link_libraries(${PROJECT_NAME} PUBLIC
                $<LINK_LIBRARY:WHOLE_ARCHIVE,libuv::uv_a>
        )
    else()
        target_link_libraries (${PROJECT_NAME} PUBLIC libuv::uv)
    endif()

    if (MANAPICORE_BUILD_TYPE STREQUAL "exe" AND MANAPICORE_BUILD_METHOD STREQUAL "default")
        target_link_libraries(${PROJECT_NAME} PUBLIC libpq::libpq)
    endif ()

    if (MANAPICORE_CPPTRACE_DEPENDENCY)
        target_link_libraries(${PROJECT_NAME} PUBLIC cpptrace::cpptrace)
    endif ()

    if (MANAPICORE_GMP_DEPENDENCY)
        target_link_libraries(${PROJECT_NAME} PUBLIC gmp::gmp)
    endif ()

    if (MANAPICORE_CURL_DEPENDENCY)
        target_link_libraries(${PROJECT_NAME} PUBLIC CURL::libcurl)
    endif ()

    if (MANAPICORE_ZLIB_DEPENDENCY)
        target_link_libraries(${PROJECT_NAME} PUBLIC ZLIB::ZLIB)
    endif ()

    if (MANAPICORE_OPENSSL_DEPENDENCY)
        target_link_libraries(${PROJECT_NAME} PUBLIC openssl::openssl)
    endif ()

    if (MANAPICORE_WOLFSSL_DEPENDENCY)
        target_link_libraries(${PROJECT_NAME} PUBLIC wolfssl::wolfssl)
    endif ()

    if (MANAPICORE_QUICHE_DEPENDENCY)
        target_link_libraries(${PROJECT_NAME} PUBLIC quiche::quiche)
    endif ()

    if (MANAPICORE_TQUIC_DEPENDENCY)
        target_link_libraries(${PROJECT_NAME} PUBLIC tquic::tquic)
    endif ()

    if (MANAPICORE_BROTLI_DEPENDENCY)
        target_link_libraries(${PROJECT_NAME} PUBLIC brotli::brotli)
    endif ()


    if (MANAPICORE_ZSTD_DEPENDENCY)
        target_link_libraries(${PROJECT_NAME} PUBLIC ${zstd_COMPONENT_NAMES})
    endif ()

    if (MANAPICORE_NGHTTP2_DEPENDENCY)
        target_link_libraries(${PROJECT_NAME} PUBLIC libnghttp2::libnghttp2)
    endif ()

    target_link_libraries(${PROJECT_NAME} PUBLIC
            ${CONAN_LIBS}
    )
else ()
    message(STATUS "libuv: libs=${LIBUV_LIBRARIES} include=${LIBUV_INCLUDE_DIRS}")
    target_link_libraries       (${PROJECT_NAME} PUBLIC "$<LINK_LIBRARY:WHOLE_ARCHIVE,${LIBUV_LIBRARIES}>")
    target_include_directories  (${PROJECT_NAME} PUBLIC ${LIBUV_INCLUDE_DIRS})

    if (MANAPICORE_BUILD_TYPE STREQUAL "exe")
        message(STATUS "libpq: libs=${PostgreSQL_LIBRARIES} include=${PostgreSQL_INCLUDE_DIRS}")
        target_link_libraries(${PROJECT_NAME} PUBLIC ${PostgreSQL_LIBRARIES})
        target_include_directories(${PROJECT_NAME} PUBLIC ${PostgreSQL_INCLUDE_DIRS})
    endif()

    if (MANAPICORE_QT_DEPENDENCY)
        message(STATUS "qt: libs=Qt6::Core Qt6::Widgets Qt6::Quick")
        target_link_libraries(${PROJECT_NAME} PUBLIC Qt6::Core Qt6::Widgets Qt6::Quick)
    endif ()

    if (MANAPICORE_GMP_DEPENDENCY)
        message(STATUS "gmp: libs=${GMP_LIBRARIES} include=${GMP_INCLUDE_DIRS}")
        target_link_libraries(${PROJECT_NAME} PUBLIC ${GMP_LIBRARIES})
        target_include_directories(${PROJECT_NAME} PUBLIC ${GMP_INCLUDE_DIRS})
    endif ()

    if (MANAPICORE_CURL_DEPENDENCY)
        message(STATUS "curl: libs=${CURL_LIBRARIES} include=${CURL_INCLUDE_DIRS}")
        target_link_libraries(${PROJECT_NAME} PUBLIC ${CURL_LIBRARIES})
        target_include_directories(${PROJECT_NAME} PUBLIC ${CURL_INCLUDE_DIRS})

        if (MANAPICORE_CURL_STATIC)
            # a static libcurl does not export __imp_ symbols: curl.h must not
            # declare the functions as dllimport (Windows)
            target_compile_definitions(${PROJECT_NAME} PUBLIC CURL_STATICLIB)
        endif ()
    endif ()

    if (MANAPICORE_ZLIB_DEPENDENCY)
        message(STATUS "zlib: libs=${ZLIB_LIBRARIES} include=${ZLIB_INCLUDE_DIRS}")
        target_link_libraries(${PROJECT_NAME} PUBLIC ${ZLIB_LIBRARIES})
        target_include_directories(${PROJECT_NAME} PUBLIC ${ZLIB_INCLUDE_DIRS})
    endif ()

    if (MANAPICORE_OPENSSL_DEPENDENCY)
        message(STATUS "openssl: libs=${OPENSSL_LIBRARIES} include=${OPENSSL_INCLUDE_DIRS}")
        target_link_libraries(${PROJECT_NAME} PUBLIC ${OPENSSL_LIBRARIES})
        target_include_directories(${PROJECT_NAME} PUBLIC ${OPENSSL_INCLUDE_DIRS})
    endif ()

    if (MANAPICORE_WOLFSSL_DEPENDENCY)
        message(STATUS "wolfssl: libs=${WOLFSSL_LIBRARIES} include=${WOLFSSL_INCLUDE_DIRS}")
        target_link_libraries(${PROJECT_NAME} PUBLIC ${WOLFSSL_LIBRARIES})
        target_include_directories(${PROJECT_NAME} PUBLIC ${WOLFSSL_INCLUDE_DIRS})
    endif ()


    if (MANAPICORE_QUICHE_DEPENDENCY)
        message(STATUS "quiche: libs=${QUICHE_LIBRARIES} include=${QUICHE_INCLUDE_DIRS}")
        target_link_libraries(${PROJECT_NAME} PUBLIC ${QUICHE_LIBRARIES})
        target_include_directories(${PROJECT_NAME} PUBLIC ${QUICHE_INCLUDE_DIRS})
    endif ()

    if (MANAPICORE_MSQUIC_DEPENDENCY)
        message(STATUS "msquic: libs=${MSQUIC_LIBRARIES} include=${MSQUIC_INCLUDE_DIRS}")
        target_link_libraries(${PROJECT_NAME} PUBLIC ${MSQUIC_LIBRARIES})
        target_include_directories(${PROJECT_NAME} PUBLIC ${MSQUIC_INCLUDE_DIRS})
    endif ()

    if (MANAPICORE_TQUIC_DEPENDENCY)
        message(STATUS "tquic: libs=${TQUIC_LIBRARIES} include=${TQUIC_INCLUDE_DIRS}")
        target_link_libraries(${PROJECT_NAME} PUBLIC ${TQUIC_LIBRARIES})
        target_include_directories(${PROJECT_NAME} PUBLIC ${TQUIC_INCLUDE_DIRS})
    endif ()

    if (MANAPICORE_BROTLI_DEPENDENCY)
        message(STATUS "brotli: libs=${BROTLI_LIBRARIES} include=${BROTLI_INCLUDE_DIRS}")
        target_link_libraries(${PROJECT_NAME} PUBLIC ${BROTLI_LIBRARIES})
        target_include_directories(${PROJECT_NAME} PUBLIC ${BROTLI_INCLUDE_DIRS})
    endif ()

    if (MANAPICORE_ZSTD_DEPENDENCY)
        message(STATUS "zstd: libs=${ZSTD_LIBRARIES} include=${ZSTD_INCLUDE_DIRS}")
        target_link_libraries(${PROJECT_NAME} PUBLIC ${ZSTD_LIBRARIES})
        target_include_directories(${PROJECT_NAME} PUBLIC ${ZSTD_INCLUDE_DIRS})
    endif ()


    if (MANAPICORE_NGHTTP2_DEPENDENCY)
        message(STATUS "nghttp2: libs=${LIBNGHTTP2_LIBRARIES} include=${LIBNGHTTP2_INCLUDE_DIRS}")
        target_link_libraries(${PROJECT_NAME} PUBLIC ${LIBNGHTTP2_LIBRARIES})
        target_include_directories(${PROJECT_NAME} PUBLIC ${LIBNGHTTP2_INCLUDE_DIRS})
    endif ()

    if (MANAPICORE_CPPTRACE_DEPENDENCY)
        message(STATUS "cpptrace: libs=${CPPTRACE_LIBRARIES} ${CPPTRACE_DWARF_LIBRARIES} include=${CPPTRACE_INCLUDE_DIRS}")
        target_link_libraries(${PROJECT_NAME} PUBLIC ${CPPTRACE_LIBRARIES} ${CPPTRACE_DWARF_LIBRARIES})
        target_include_directories(${PROJECT_NAME} PUBLIC ${CPPTRACE_INCLUDE_DIRS})
    endif ()

    if (NOT EXISTS "${CMAKE_BINARY_DIR}/include/uv.h")
        if (MANAPICORE_LIBUV_INSTALL_DIR)
            set(copy_MANAPICORE_LIBUV_INSTALL_DIR ${MANAPICORE_LIBUV_INSTALL_DIR}/include)
        else()
            if (LIBUV_INCLUDE_DIRS)
                set(copy_MANAPICORE_LIBUV_INSTALL_DIR ${LIBUV_INCLUDE_DIRS})
            else()
                if (EXISTS "/usr/include/uv.h")
                    set(copy_MANAPICORE_LIBUV_INSTALL_DIR "/usr/include")
                elseif (EXISTS "/usr/include/x86_64-linux-gnu/uv.h")
                    set(copy_MANAPICORE_LIBUV_INSTALL_DIR "/usr/include/x86_64-linux-gnu")
                elseif (MANAPICORE_INSTALL_ARCH)
                    set(copy_MANAPICORE_LIBUV_INSTALL_DIR "/usr/include${MANAPICORE_INSTALL_ARCH}")
                endif()
            endif()
        endif()
        message(STATUS "copy_MANAPICORE_LIBUV_INSTALL_DIR=${copy_MANAPICORE_LIBUV_INSTALL_DIR}")
        if (EXISTS "${copy_MANAPICORE_LIBUV_INSTALL_DIR}/uv.h")
            file(COPY ${copy_MANAPICORE_LIBUV_INSTALL_DIR}/uv DESTINATION ${CMAKE_BINARY_DIR}/include/ext FILES_MATCHING PATTERN "*.h")
            file(COPY ${copy_MANAPICORE_LIBUV_INSTALL_DIR}/uv.h DESTINATION ${CMAKE_BINARY_DIR}/include/ext FILES_MATCHING PATTERN "*.h")

            if (NOT EXISTS "${CMAKE_BINARY_DIR}/include/ext/uv.h")
                message( FATAL_ERROR "Failed to copy uv.h from ${libuv_CONAN_INCLUDE_DIRS}" )
            endif()
        endif()
    endif()

endif ()

if (MANAPICORE_GMP_DEPENDENCY_FETCH)
    add_dependencies(${PROJECT_NAME} gmp)
endif ()

if (MANAPICORE_ZLIB_DEPENDENCY_FETCH)
    add_dependencies(${PROJECT_NAME} zlib)
endif ()

if (MANAPICORE_ZSTD_DEPENDENCY_FETCH)
    add_dependencies(${PROJECT_NAME} zstd)
endif ()

if (MANAPICORE_BROTLI_DEPENDENCY_FETCH)
    add_dependencies(${PROJECT_NAME} brotli)
endif ()

if (MANAPICORE_LIBUV_DEPENDENCY_FETCH)
    add_dependencies(${PROJECT_NAME} libuv)
endif ()


if (MANAPICORE_OPENSSL_DEPENDENCY_FETCH)
    add_dependencies(${PROJECT_NAME} openssl)
endif ()

if (MANAPICORE_NGHTTP2_DEPENDENCY_FETCH)
    add_dependencies(${PROJECT_NAME} libnghttp2)
endif ()

if (MANAPICORE_WOLFSSL_DEPENDENCY_FETCH)
    add_dependencies(${PROJECT_NAME} wolfssl)
endif()

if (MANAPICORE_CURL_DEPENDENCY_FETCH)
    add_dependencies(${PROJECT_NAME} curl)
endif ()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_precompile_headers(${PROJECT_NAME} PRIVATE
            <vector>
            <string>
            <map>
            <unordered_map>
            <memory>
            <algorithm>
            <filesystem>
            <cstring>
            <functional>
            <deque>
            <limits>
    )
endif()

if (WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE iphlpapi dbghelp userenv ole32 synchronization bcrypt)
endif()

if(BUILD_SHARED_LIBS)
    message(STATUS "shared build")
else ()
    message(STATUS "static build")
    set(OPENSSL_USE_STATIC_LIBS TRUE)
endif ()

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(${PROJECT_NAME} PRIVATE -pipe -fno-semantic-interposition)
endif()

if (CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(${PROJECT_NAME} PRIVATE -fno-stack-check -fno-address-sanitizer-use-after-scope)
endif()

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 14)
    if (WIN32)

    else ()
        if (MANAPICORE_STD_BACKTRACE_DEPENDENCY)
            find_library(STDCPPEXP_LIBRARY NAMES stdc++exp)
            target_link_libraries(${PROJECT_NAME} PRIVATE stdc++exp)
        endif()
    endif()
else()
    if (MANAPICORE_STD_BACKTRACE_DEPENDENCY)
        target_link_libraries(${PROJECT_NAME} PRIVATE stdc++_libbacktrace)
    endif ()
endif()

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /MP)
endif()
# Include public headers from the folder
target_include_directories  (${PROJECT_NAME} PRIVATE include)
target_include_directories  (${PROJECT_NAME} PRIVATE ${CMAKE_BINARY_DIR}/include)
target_include_directories  (${PROJECT_NAME} PRIVATE ${CMAKE_BINARY_DIR}/generated)

if (WIN32)
    # set(CMAKE_EXE_LINKER_FLAGS ${CMAKE_EXE_LINKER_FLAGS} "/FS")
endif ()

if (MANAPICORE_ENABLE_TESTS AND MANAPICORE_BUILD_TYPE STREQUAL "lib")
    message(STATUS "Enable Testing")

    add_subdirectory(./tests)

    enable_testing()
else ()
    message(STATUS "Disable Testing")
endif ()

if (MANAPICORE_BUILD_TYPE STREQUAL "exe")
    # nothing
else ()
    set(pc_libs_private)
    set(pc_req_private)
    set(pc_req_public)

    # If we want to install library
    target_compile_options(${PROJECT_NAME} PRIVATE
            $<$<CXX_COMPILER_ID:MSVC>:/Zi>
            $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-ggdb>
    )

    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.pc DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)

    if (MANAPICORE_INSTALL_ARCH)
        set(CMAKE_INSTALL_LIBDIR ${CMAKE_INSTALL_LIBDIR}${MANAPICORE_INSTALL_ARCH})
        set(CMAKE_INSTALL_INCLUDEDIR ${CMAKE_INSTALL_INCLUDEDIR}${MANAPICORE_INSTALL_ARCH})
    endif ()


    install(TARGETS ${PROJECT_NAME} EXPORT manapicore-targets
            ARCHIVE  DESTINATION ${CMAKE_INSTALL_LIBDIR}
            LIBRARY  DESTINATION ${CMAKE_INSTALL_LIBDIR}
            RUNTIME  DESTINATION ${CMAKE_INSTALL_BINDIR}
            INCLUDES  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
#            FILE_SET CXX_MODULES
#            DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}/src
#            CXX_MODULES_BMI
#            DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}/bmi-${CMAKE_CXX_COMPILER_ID}_$<CONFIG>
#            FILE_SET HEADERS DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/${PROJECTNAME}
    )

    install(DIRECTORY include/manapicore/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/${PROJECT_NAME})
    install(DIRECTORY ${CMAKE_BINARY_DIR}/include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/${PROJECT_NAME})

    install(EXPORT manapicore-targets
            DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
#            CXX_MODULES_DIRECTORY .
    )

    set_target_properties(${PROJECT_NAME} PROPERTIES
            COMPILE_PDB_NAME ${PROJECT_NAME}
            COMPILE_PDB_OUTPUT_DIRECTORY ${CMAKE_INSTALL_BINDIR}
    )

    install(FILES cmake/manapicore-config.cmake
            DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
    )
    #
    #    export(TARGETS ${PROJECT_NAME} FILE ManapiHttpConfig.cmake)
endif ()

# lib must be replaced with CMAKE_INSTALL_LIBDIR
#include("${manapicore_PACKAGE_FOLDER_DEBUG}/lib/cmake/manapicore/manapicore-config.cmake")
#
#set_target_properties(manapicore::manapicore PROPERTIES
#        CXX_EXTENSIONS "OFF"
#        CXX_MODULE_STD ""
#        IMPORTED_CXX_MODULES_COMPILE_DEFINITIONS "MANAPICORE_HTTP_BUILD_DEBUG;MANAPICORE_QUICHE_VERSION=\"0.24.4\";MANAPICORE_HTTP_AS_LIBRARY"
#        IMPORTED_CXX_MODULES_COMPILE_FEATURES "cxx_std_23"
#        IMPORTED_CXX_MODULES_INCLUDE_DIRECTORIES "/home/Timur/.conan2/p/b/manap001c9f726cfa4/b/include;/home/Timur/.conan2/p/b/manap001c9f726cfa4/b/build/Debug/include;/home/Timur/.conan2/p/b/manap001c9f726cfa4/b/build/Debug/generated;${manapicore_PACKAGE_FOLDER_DEBUG}/include/manapicore"
#        INTERFACE_COMPILE_FEATURES "cxx_std_23"
#        INTERFACE_INCLUDE_DIRECTORIES "${manapicore_PACKAGE_FOLDER_DEBUG}/include/manapicore"
#)
#
#target_sources(manapicore::manapicore
#        INTERFACE
#        FILE_SET "CXX_MODULES"
#        TYPE "CXX_MODULES"
#        BASE_DIRS "${manapicore_PACKAGE_FOLDER_DEBUG}/lib/cmake/manapicore/src"
#        FILES "${manapicore_PACKAGE_FOLDER_DEBUG}/lib/cmake/manapicore/src/ManapiJson.cppm"
#)
#
#set_property(TARGET "manapicore::manapicore"
#        PROPERTY IMPORTED_CXX_MODULES_DEBUG
#        "manapi=${manapicore_PACKAGE_FOLDER_DEBUG}/lib/cmake/manapicore/src/ManapiJson.cppm,${manapicore_PACKAGE_FOLDER_DEBUG}/lib/cmake/manapicore/bmi-GNU_Debug/manapi.gcm"
#)