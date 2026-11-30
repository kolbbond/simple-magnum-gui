# External dependencies for simple-magnum-gui
# Build order matters: corrade -> magnum -> magnum-integration

# Corrade options
set(CORRADE_BUILD_TESTS OFF CACHE BOOL "" FORCE)

# Emscripten-specific configuration
if(EMSCRIPTEN)
    # Use EmscriptenApplication for WASM builds
    set(MAGNUM_WITH_EMSCRIPTENAPPLICATION ON CACHE BOOL "" FORCE)
    set(MAGNUM_WITH_SDL2APPLICATION OFF CACHE BOOL "" FORCE)
    # Magnum defaults to WebGL 1 here, but we link WebGL 2 only; a mismatch aborts at context creation
    set(MAGNUM_TARGET_GLES2 OFF CACHE BOOL "" FORCE)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -s USE_WEBGL2=1 -s ALLOW_MEMORY_GROWTH=1")
else()
    # Desktop: use SDL2Application
    set(MAGNUM_WITH_EMSCRIPTENAPPLICATION OFF CACHE BOOL "" FORCE)
    set(MAGNUM_WITH_SDL2APPLICATION ON CACHE BOOL "" FORCE)
endif()

# Magnum options (common)
set(MAGNUM_WITH_GL ON CACHE BOOL "" FORCE)
set(MAGNUM_WITH_MESHTOOLS ON CACHE BOOL "" FORCE)
set(MAGNUM_WITH_PRIMITIVES ON CACHE BOOL "" FORCE)
set(MAGNUM_WITH_SHADERS ON CACHE BOOL "" FORCE)
set(MAGNUM_WITH_TRADE ON CACHE BOOL "" FORCE)
set(MAGNUM_WITH_TEXT ON CACHE BOOL "" FORCE)
set(MAGNUM_WITH_MAGNUMFONT ON CACHE BOOL "" FORCE)
set(MAGNUM_WITH_SCENEGRAPH ${ENABLE_SCENEGRAPH} CACHE BOOL "" FORCE)
set(MAGNUM_BUILD_TESTS OFF CACHE BOOL "" FORCE)

# Disable DebugTools on Windows (has DLL export issues with template math classes)
if(WIN32)
    set(MAGNUM_WITH_DEBUGTOOLS OFF CACHE BOOL "" FORCE)
endif()

# Magnum Plugins options
set(MAGNUM_WITH_ANYIMAGEIMPORTER ON CACHE BOOL "" FORCE)
set(MAGNUM_WITH_STBIMAGEIMPORTER ON CACHE BOOL "" FORCE)
set(MAGNUM_WITH_ANYSCENEIMPORTER ON CACHE BOOL "" FORCE)
set(MAGNUM_WITH_OBJIMPORTER ON CACHE BOOL "" FORCE)
# GuiBase::screenshot: compressed PNG/JPEG through bundled stb (no external library)
set(MAGNUM_WITH_ANYIMAGECONVERTER ON CACHE BOOL "" FORCE)
set(MAGNUM_WITH_STBIMAGECONVERTER ON CACHE BOOL "" FORCE)
set(MAGNUM_BUILD_PLUGINS_STATIC OFF CACHE BOOL "" FORCE)

# Magnum Integration options (imgui is a submodule inside magnum-integration)
set(MAGNUM_WITH_IMGUIINTEGRATION ON CACHE BOOL "" FORCE)

# Build in order
# libs in lib/, plugins in lib/magnum/<kind>/ -> relocatable without LD_LIBRARY_PATH
if(APPLE)
    set(CMAKE_INSTALL_RPATH "@loader_path;@loader_path/../..")
elseif(UNIX)
    set(CMAKE_INSTALL_RPATH "$ORIGIN;$ORIGIN/../..")
endif()

# SMG_INSTALL governs smg and the deps it vendors together: without it, a parent's install would
# ship Corrade/Magnum but no libsmg. EXCLUDE_FROM_ALL drops their install rules; smg depends on the
# runtime-loaded plugins explicitly so they still build.
if(SMG_INSTALL)
    set(_smg_external_mode "")
else()
    set(_smg_external_mode EXCLUDE_FROM_ALL)
endif()
add_subdirectory(corrade ${_smg_external_mode})
add_subdirectory(magnum ${_smg_external_mode})
add_subdirectory(magnum-plugins ${_smg_external_mode})
add_subdirectory(magnum-integration ${_smg_external_mode})
unset(_smg_external_mode)

# every dynamic plugin the vendored trees enabled, so smg can depend on them (EXCLUDE_FROM_ALL)
function(_smg_collect_plugins dir out)
    get_property(_targets DIRECTORY ${dir} PROPERTY BUILDSYSTEM_TARGETS)
    foreach(_target IN LISTS _targets)
        get_target_property(_type ${_target} TYPE)
        if(_type STREQUAL "MODULE_LIBRARY")
            list(APPEND ${out} ${_target})
        endif()
    endforeach()
    get_property(_subdirs DIRECTORY ${dir} PROPERTY SUBDIRECTORIES)
    foreach(_subdir IN LISTS _subdirs)
        _smg_collect_plugins(${_subdir} ${out})
    endforeach()
    set(${out} ${${out}} PARENT_SCOPE)
endfunction()
set(SMG_VENDORED_PLUGINS "")
_smg_collect_plugins(${CMAKE_CURRENT_SOURCE_DIR} SMG_VENDORED_PLUGINS)
set(SMG_VENDORED_PLUGINS ${SMG_VENDORED_PLUGINS} PARENT_SCOPE)

# ImPlot/ImPlot3D don't have CMakeLists - sources are included directly by smg
# Just expose the directories
set(SMG_IMPLOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/implot" CACHE PATH "" FORCE)
set(SMG_IMPLOT3D_DIR "${CMAKE_CURRENT_SOURCE_DIR}/implot3d" CACHE PATH "" FORCE)
