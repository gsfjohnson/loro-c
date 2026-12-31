# loro-c test suite — the loro-cpp-shaped permanent suite (RESHAPE Phase 7).
#
# Each test is a standalone executable returning 0 on success (1 = assertion failure,
# 2 = exception), registered with CTest. The bulk are loro-cpp's own tests/*.cpp, adopted
# here verbatim so loro-c's public <loro.hpp> is held to loro-cpp's behaviour. They include
# "test_helpers.hpp" (co-located) and <loro.hpp> / <loro/loro_ext.hpp> (from loro::loro).
#
# test_value_fidelity and test_cursor are loro-c-authored: they cover blind spots loro-cpp's
# own tests miss (kDouble{2.0} + kBinary typed-value fidelity; the fleshed-out Cursor surface).

set(_loro_tests
    # Adopted from loro-cpp/tests (one per UDL interface).
    test_smoke test_doc test_text test_map test_list test_movable_list test_tree test_counter
    test_awareness test_ephemeral_store test_undo test_fractional_index test_version_vector
    test_jsonpath test_subscriptions test_ext
    # loro-c-authored, covering loro-cpp's blind spots.
    test_value_fidelity test_cursor test_text_utf8
    # Issue #2: nested-container id resolution + list/map mark values.
    test_get_container test_text_mark)

foreach(_t IN LISTS _loro_tests)
    add_executable(loro_${_t} ${_t}.cpp)
    target_link_libraries(loro_${_t} PRIVATE loro::loro)
    # "test_helpers.hpp" lives alongside the tests; make the include path explicit.
    target_include_directories(loro_${_t} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME ${_t} COMMAND loro_${_t})
    # In manual (non-Corrosion) mode, wait for the cargo staticlib build.
    if(TARGET loro_cargo_build)
        add_dependencies(loro_${_t} loro_cargo_build)
    endif()
endforeach()

# Proves the C ABI is usable from plain C (compiled as C, not C++).
add_executable(loro_test_c_only test_c_only.c)
target_link_libraries(loro_test_c_only PRIVATE loro::loro)
target_compile_definitions(loro_test_c_only PRIVATE
    LORO_TEST_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
add_test(NAME test_c_only COMMAND loro_test_c_only)
if(TARGET loro_cargo_build)
    add_dependencies(loro_test_c_only loro_cargo_build)
endif()

# macOS: loro-c has to link next to another Rust library, with either one first and whether
# or not the other has its own allocator (see cmake/PrelinkMacos.cmake).
if(LORO_PRELINKED_ARCHIVE)
    add_test(NAME test_macos_exports COMMAND sh
        ${CMAKE_CURRENT_SOURCE_DIR}/check_macos_exports.sh ${LORO_PRELINKED_ARCHIVE})

    # Same rustc and target as loro-c: only then do the two libraries' symbols collide.
    set(_second_target "${LORO_CARGO_TARGET}")
    if(NOT _second_target)
        set(_second_target "${Rust_CARGO_TARGET}")
    endif()
    foreach(_alloc default own)
        set(_second "${CMAKE_CURRENT_BINARY_DIR}/libsecond_rust_${_alloc}.a")
        add_custom_command(
            OUTPUT "${_second}"
            COMMAND ${LORO_RUSTC_COMMAND} --edition 2021 -O --crate-type staticlib
                "$<$<BOOL:${_second_target}>:--target=${_second_target}>"
                "$<$<STREQUAL:${_alloc},own>:--cfg=own_allocator>"
                -o "${_second}" "${CMAKE_CURRENT_SOURCE_DIR}/second_rust.rs"
            DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/second_rust.rs"
            COMMAND_EXPAND_LISTS
            VERBATIM
        )
        add_custom_target(second_rust_${_alloc} DEPENDS "${_second}")

        # By path rather than through loro::loro, whose archive always comes last.
        set(_link_loro_first "${LORO_PRELINKED_ARCHIVE}" "${_second}")
        set(_link_loro_last "${_second}" "${LORO_PRELINKED_ARCHIVE}")
        foreach(_order loro_first loro_last)
            set(_t second_rust_${_alloc}_${_order})
            add_executable(loro_test_${_t} test_second_rust.c)
            target_include_directories(loro_test_${_t} PRIVATE ${PROJECT_SOURCE_DIR}/include)
            target_link_libraries(loro_test_${_t} PRIVATE ${_link_${_order}})
            add_dependencies(loro_test_${_t} loro_prelink second_rust_${_alloc})
            add_test(NAME test_${_t} COMMAND loro_test_${_t})
        endforeach()
    endforeach()
endif()
