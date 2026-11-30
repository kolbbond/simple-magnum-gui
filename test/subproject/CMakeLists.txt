# smg as a subproject (add_subdirectory / FetchContent): smg::smg resolves from the build tree,
# and SMG_INSTALL defaults OFF: neither smg nor its vendored Corrade/Magnum add install rules.
cmake_minimum_required(VERSION 3.16)
project(smg-subproject LANGUAGES C CXX)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../.. smg)

add_executable(smg_subproject main.cpp)
target_link_libraries(smg_subproject PRIVATE smg::smg)
# opt-in plugins are only built for a subproject through smg's dependency on them
if(MAGNUM_WITH_FREETYPEFONT)
    target_compile_definitions(smg_subproject PRIVATE SMG_SUBPROJECT_FREETYPE)
endif()

enable_testing()
add_test(NAME smg_subproject COMMAND smg_subproject)

# where outputs land, for scripts/check_subproject.sh to compare across reconfigures
set(_dirs "smg-linker $<TARGET_LINKER_FILE_DIR:smg>\n")
foreach(_t smg smg_subproject Magnum MagnumText StbImageConverter)
    string(APPEND _dirs "${_t} $<TARGET_FILE_DIR:${_t}>\n")
endforeach()
if(MAGNUM_WITH_FREETYPEFONT)
    string(APPEND _dirs "FreeTypeFont $<TARGET_FILE:FreeTypeFont>\n")
endif()
file(GENERATE OUTPUT ${CMAKE_BINARY_DIR}/smg-output-dirs.txt CONTENT "${_dirs}")
