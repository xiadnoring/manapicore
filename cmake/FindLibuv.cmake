# - Try to find libev
# Once done this will define
#  LIBEV_FOUND        - System has libev
#  LIBEV_INCLUDE_DIRS - The libev include directories
#  LIBEV_LIBRARIES    - The libraries needed to use libev

find_path(LIBUV_INCLUDE_DIRS
        NAMES uv.h
)
find_library(LIBUV_LIBRARIES
        NAMES uv
)

include(FindPackageHandleStandardArgs)

find_package_handle_standard_args(Libuv REQUIRED_VARS
        LIBUV_LIBRARIES LIBUV_INCLUDE_DIRS
)

mark_as_advanced(LIBUV_INCLUDE_DIRS LIBUV_LIBRARIES)