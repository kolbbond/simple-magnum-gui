# smg as a subproject (add_subdirectory / FetchContent): smg::smg resolves from the build tree,
# and smg adds no install rules or CPack config of its own.
cmake_minimum_required(VERSION 3.16)
project(smg-subproject LANGUAGES C CXX)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../.. smg)

add_executable(smg_subproject main.cpp)
target_link_libraries(smg_subproject PRIVATE smg::smg)

enable_testing()
add_test(NAME smg_subproject COMMAND smg_subproject)
