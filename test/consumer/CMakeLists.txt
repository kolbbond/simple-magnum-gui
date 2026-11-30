# Out-of-tree consumer: builds against an *installed* smg via find_package only,
# the way downstream projects do. Configure with -DCMAKE_PREFIX_PATH=<smg prefix>.
cmake_minimum_required(VERSION 3.16)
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

# real window path: needs a GL context (a display, or xvfb-run on headless CI). Headless callers
# pass -DSMG_CONSUMER_GUI=OFF, or split runs with `ctest -LE gui` / `ctest -L gui`
option(SMG_CONSUMER_GUI "register the consumer tests that open a window" ON)
if(SMG_CONSUMER_GUI)
    set(SMG_CONSUMER_SHOT ${CMAKE_CURRENT_BINARY_DIR}/consumer.png)
    add_test(NAME smg_consumer_gui_clean COMMAND ${CMAKE_COMMAND} -E rm -f ${SMG_CONSUMER_SHOT})
    add_test(NAME smg_consumer_gui COMMAND smg_consumer --smg-hidden --smg-screenshot ${SMG_CONSUMER_SHOT})
    file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/check_png.cmake [=[
if(NOT EXISTS "${PNG}")
    message(FATAL_ERROR "${PNG} was not written")
endif()
file(SIZE "${PNG}" _size)
file(READ "${PNG}" _magic LIMIT 8 HEX)
if(_size EQUAL 0 OR NOT _magic STREQUAL "89504e470d0a1a0a")
    message(FATAL_ERROR "${PNG} is not a PNG (${_size} bytes, header ${_magic})")
endif()
]=])
    add_test(NAME smg_consumer_gui_png COMMAND ${CMAKE_COMMAND} -DPNG=${SMG_CONSUMER_SHOT} -P ${CMAKE_CURRENT_BINARY_DIR}/check_png.cmake)
    set_tests_properties(smg_consumer_gui_clean PROPERTIES FIXTURES_SETUP smg_consumer_shot_clean LABELS gui)
    set_tests_properties(smg_consumer_gui PROPERTIES FIXTURES_REQUIRED smg_consumer_shot_clean FIXTURES_SETUP smg_consumer_shot LABELS gui TIMEOUT 60)
    set_tests_properties(smg_consumer_gui_png PROPERTIES FIXTURES_REQUIRED smg_consumer_shot LABELS gui)
endif()
