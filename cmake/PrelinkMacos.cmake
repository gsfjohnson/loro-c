# PrelinkMacos.cmake — macOS only: hide everything in the Rust archive but `loro_*`.
#
# loro-c-api/src/macos_alloc.rs sets a #[global_allocator]. rustc then puts __rust_alloc and
# its three siblings in an object that every link loads, instead of one the linker may skip.
# A second Rust library built by the same rustc defines the same four names, and the app
# fails to link with "duplicate symbol". prelink-macos.sh makes them local to the archive.
#
# Included after the Rust build is set up, by either path. For a macOS Rust target it sets:
#   LORO_PRELINKED_ARCHIVE  the processed archive, the one to link, test and install
#   LORO_RUSTC_COMMAND      the rustc that built it, for the tests
#   _loro_archive_target    the target that `loro` links
#   _staticlib              the archive that the manual install rules copy
# For any other target it does nothing.

# An explicit triple decides; without one, cargo builds for the host.
set(_macos_key "${LORO_CARGO_TARGET}")
if(NOT _macos_key)
    set(_macos_key "${Rust_CARGO_TARGET}")
endif()
if(_macos_key)
    if(NOT _macos_key MATCHES "apple-darwin")
        return()
    endif()
elseif(NOT CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    return()
endif()

if(LORO_USE_CORROSION)
    get_target_property(LORO_RUSTC_COMMAND Rust::Rustc IMPORTED_LOCATION)
    set(_raw_archive "$<TARGET_FILE:loro_c_api-static>")
    set(_raw_target cargo-build_loro_c_api)
else()
    find_program(LORO_RUSTC rustc REQUIRED)
    set(LORO_RUSTC_COMMAND "${LORO_RUSTC}")
    if(LORO_RUST_TOOLCHAIN)
        set(LORO_RUSTC_COMMAND "${CMAKE_COMMAND}" -E env
            "RUSTUP_TOOLCHAIN=${LORO_RUST_TOOLCHAIN}" "${LORO_RUSTC}")
    endif()
    set(_raw_archive "${_staticlib}")
    set(_raw_target loro_cargo_build)
endif()

execute_process(COMMAND ${LORO_RUSTC_COMMAND} --print sysroot
    OUTPUT_VARIABLE _sysroot OUTPUT_STRIP_TRAILING_WHITESPACE
    COMMAND_ERROR_IS_FATAL ANY)

# Xcode has no objcopy. Rust ships LLVM's, so look in the toolchain first. Rust 1.100's does
# not start by itself: it looks for libLLVM in lib/rustlib/<host>/lib, but the library is in
# lib/. Hence DYLD_FALLBACK_LIBRARY_PATH, here and in the script, and a trial run of each one.
set(LORO_OBJCOPY "" CACHE FILEPATH
    "llvm-objcopy for the macOS prelink (empty = the Rust toolchain's, then PATH's)")
set(_objcopy "${LORO_OBJCOPY}")
if(NOT _objcopy)
    file(GLOB _candidates
        "${_sysroot}/lib/rustlib/*/bin/rust-objcopy"
        "${_sysroot}/lib/rustlib/*/bin/llvm-objcopy")
    find_program(_path_objcopy llvm-objcopy NO_CACHE
        HINTS /opt/homebrew/opt/llvm/bin /usr/local/opt/llvm/bin)
    if(_path_objcopy)
        list(APPEND _candidates "${_path_objcopy}")
    endif()
    foreach(_candidate IN LISTS _candidates)
        execute_process(COMMAND "${CMAKE_COMMAND}" -E env
                "DYLD_FALLBACK_LIBRARY_PATH=${_sysroot}/lib" "${_candidate}" --version
            RESULT_VARIABLE _result OUTPUT_QUIET ERROR_QUIET)
        if(_result EQUAL 0)
            set(_objcopy "${_candidate}")
            break()
        endif()
    endforeach()
endif()
if(NOT _objcopy)
    message(FATAL_ERROR
        "loro-c needs llvm-objcopy to build for macOS, and this Rust toolchain has none that "
        "runs. Run `rustup component add llvm-tools`, or set LORO_OBJCOPY to an llvm-objcopy.")
endif()
message(STATUS "loro-c: macOS prelink uses ${_objcopy}")

set(LORO_PRELINKED_ARCHIVE "${CMAKE_CURRENT_BINARY_DIR}/prelinked/libloro_c_api.a")
add_custom_command(
    OUTPUT "${LORO_PRELINKED_ARCHIVE}"
    COMMAND sh "${CMAKE_CURRENT_LIST_DIR}/prelink-macos.sh"
        "${_objcopy}" "${_sysroot}/lib" "${_raw_archive}" "${LORO_PRELINKED_ARCHIVE}"
    DEPENDS "${_raw_archive}" ${_raw_target} "${CMAKE_CURRENT_LIST_DIR}/prelink-macos.sh"
    COMMENT "Hiding all but loro_* in the macOS archive"
    VERBATIM
)
add_custom_target(loro_prelink ALL DEPENDS "${LORO_PRELINKED_ARCHIVE}")
add_dependencies(loro_prelink ${_raw_target})

add_library(loro_c_api_prelinked INTERFACE)
add_dependencies(loro_c_api_prelinked loro_prelink)
target_link_libraries(loro_c_api_prelinked INTERFACE "${LORO_PRELINKED_ARCHIVE}")

set(_loro_archive_target loro_c_api_prelinked)
set(_staticlib "${LORO_PRELINKED_ARCHIVE}")
