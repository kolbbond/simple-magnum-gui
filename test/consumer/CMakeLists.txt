# Out-of-tree consumer: builds against an *installed* smg via find_package only,
# the way downstream projects do. Configure with -DCMAKE_PREFIX_PATH=<smg prefix>.
cmake_minimum_required(VERSION 3.17) # cmake -E rm
project(smg-consumer LANGUAGES CXX)

find_package(smg 0.1 CONFIG REQUIRED)

# a stray system Magnum/Corrade would compile and link fine, then mismatch libsmg at runtime
get_filename_component(SMG_CONSUMER_PREFIX "${smg_DIR}/../../.." REALPATH)
foreach(_dir IN ITEMS MAGNUM_INCLUDE_DIR CORRADE_INCLUDE_DIR)
    get_filename_component(_real "${${_dir}}" REALPATH)
    string(FIND "${_real}" "${SMG_CONSUMER_PREFIX}/" _pos)
    if(NOT _pos EQUAL 0)
        message(FATAL_ERROR "${_dir}=${_real} is outside the smg prefix ${SMG_CONSUMER_PREFIX}")
    endif()
endforeach()

add_executable(smg_consumer main.cpp)
target_link_libraries(smg_consumer PRIVATE smg::smg)
target_compile_definitions(smg_consumer PRIVATE SMG_CONSUMER_PREFIX="${SMG_CONSUMER_PREFIX}")

enable_testing()
add_test(NAME smg_consumer COMMAND smg_consumer)
set_tests_properties(smg_consumer PROPERTIES LABELS unit)

# needs a display: CI runs `ctest -L gui` under xvfb-run with LIBGL_ALWAYS_SOFTWARE=1.
# Headless callers without xvfb pass -DSMG_CONSUMER_GUI=OFF (or run `ctest -LE gui`).
option(SMG_CONSUMER_GUI "register the consumer tests that open a window" ON)
if(SMG_CONSUMER_GUI)
    add_executable(smg_consumer_gui gui_main.cpp)
    target_link_libraries(smg_consumer_gui PRIVATE smg::smg)

    set(SMG_CONSUMER_PNG "${CMAKE_CURRENT_BINARY_DIR}/consumer_gui.png")
    add_test(NAME smg_consumer_gui_clean COMMAND ${CMAKE_COMMAND} -E rm -f "${SMG_CONSUMER_PNG}")
    add_test(NAME smg_consumer_gui COMMAND smg_consumer_gui --smg-hidden --smg-frames 5 --smg-screenshot "${SMG_CONSUMER_PNG}")
    add_test(NAME smg_consumer_gui_png COMMAND ${CMAKE_COMMAND} -DPNG=${SMG_CONSUMER_PNG} -P "${CMAKE_CURRENT_SOURCE_DIR}/check_png.cmake")
    set_tests_properties(smg_consumer_gui_clean PROPERTIES LABELS gui FIXTURES_SETUP smg_gui_clean)
    set_tests_properties(smg_consumer_gui PROPERTIES LABELS gui FIXTURES_REQUIRED smg_gui_clean FIXTURES_SETUP smg_gui_shot)
    set_tests_properties(smg_consumer_gui_png PROPERTIES LABELS gui FIXTURES_REQUIRED smg_gui_shot)
endif()
