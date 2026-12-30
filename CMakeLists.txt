# SPDX-License-Identifier: MIT
prepare_source(pkgconf pkgconf/pkgconf 5a281f1f1392222513dea30ddcf893b404030b72 libpkgconf/pkg.c)
set(src "${CMAKE_CURRENT_SOURCE_DIR}/upstream")
set(gen "${CMAKE_CURRENT_BINARY_DIR}")
file(STRINGS "${src}/meson.build" version_line REGEX "^  version : '" LIMIT_COUNT 1)
string(REGEX MATCH "[0-9]+[.][0-9]+[.][0-9]+" PKGCONF_VERSION "${version_line}")
configure_file(config.h.in libpkgconf/config.h @ONLY)
file(GLOB library_sources CONFIGURE_DEPENDS "${src}/libpkgconf/*.c")
add_library(pkgconf_lib STATIC dirent.c ${library_sources})
set_target_properties(pkgconf_lib PROPERTIES OUTPUT_NAME pkgconf)
target_include_directories(pkgconf_lib PUBLIC "${src}" PRIVATE "${gen}" "${src}/libpkgconf")
target_compile_definitions(pkgconf_lib PUBLIC PKGCONFIG_IS_STATIC PRIVATE _GNU_SOURCE)
target_compile_options(pkgconf_lib PRIVATE -Os)
target_link_libraries(pkgconf_lib PUBLIC EFI64DOS::runtime)
add_executable(pkgconf_cmd upstream/cli/main.c upstream/cli/core.c upstream/cli/renderer-msvc.c
    getopt_long.h)
target_include_directories(pkgconf_cmd PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${gen}" "${src}/libpkgconf" "${src}/cli" "${src}/cli/libpkgconfcli")
target_compile_definitions(pkgconf_cmd PRIVATE _GNU_SOURCE)
target_compile_options(pkgconf_cmd PRIVATE -Os)
target_link_libraries(pkgconf_cmd PRIVATE pkgconf_lib)
add_dependencies(pkgconf_cmd host-tcc)
set_target_properties(pkgconf_cmd PROPERTIES OUTPUT_NAME pkgconf.exe)

# The guest loader resolves both names through PATH. Use identical images so
# the compatibility command keeps the full CLI and its own argv[0].
add_custom_command(OUTPUT "${gen}/pkg-config.exe"
    COMMAND "${CMAKE_COMMAND}" -E copy "$<TARGET_FILE:pkgconf_cmd>" "${gen}/pkg-config.exe"
    DEPENDS pkgconf_cmd VERBATIM)
add_custom_target(pkg-config DEPENDS "${gen}/pkg-config.exe")
add_custom_target(pkgconf ALL DEPENDS pkg-config)

function(guest_pc module version library description extra)
    if(NOT version)
        message(FATAL_ERROR "Missing version for ${module}")
    endif()
    configure_file(module.pc.in "pkgconfig/${module}.pc" @ONLY)
    set(pc_files ${pc_files} "${gen}/pkgconfig/${module}.pc" PARENT_SCOPE)
endfunction()
file(STRINGS "${EFI64DOS_WORKSPACE}/system/VERSION" os_version LIMIT_COUNT 1)
file(STRINGS "${EFI64DOS_WORKSPACE}/ncurses/upstream/VERSION" curses_version LIMIT_COUNT 1)
string(REGEX MATCH "[0-9]+[.][0-9]+" curses_version "${curses_version}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${src}/meson.build" "${EFI64DOS_WORKSPACE}/system/VERSION" "${EFI64DOS_WORKSPACE}/ncurses/upstream/VERSION")
guest_pc(efi64dos "${os_version}" efi64dos_musl "EFI64-DOS native C runtime" "")
guest_pc(ncurses "${curses_version}" ncurses "EFI64-DOS terminal interface" "")
guest_pc(libpkgconf "${PKGCONF_VERSION}" pkgconf "Package metadata and dependency resolver" "/pkgconf -DPKGCONFIG_IS_STATIC")

set(media "$<TARGET_FILE:pkgconf_cmd>" "${gen}/pkg-config.exe" "$<TARGET_FILE:pkgconf_lib>")
list(APPEND media ${pc_files})
foreach(header libpkgconf.h libpkgconf-api.h bsdstubs.h iter.h stdinc.h)
    list(APPEND media "${src}/libpkgconf/${header}")
endforeach()
set_property(TARGET pkgconf_cmd PROPERTY EDOS_FILES "${media}")
