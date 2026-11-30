// Links smg::smg from a parent build tree; the ABI check catches defines that don't propagate,
// the plugin loads catch plugins that weren't built or land where Magnum doesn't look. No window.
#include <smg.hh>

#include <Corrade/PluginManager/Manager.h>
#include <Magnum/Text/AbstractFont.h>
#include <Magnum/Trade/AbstractImageConverter.h>

#include <cstdio>

template <class T>
static bool load(const char* name) {
    Corrade::PluginManager::Manager<T> manager;
    if(!(manager.load(name) & Corrade::PluginManager::LoadState::Loaded)) {
        std::printf("plugin %s failed to load\n", name);
        return false;
    }
    return true;
}

int main() {
    if(smg::scene_panel_abi_size() != sizeof(smg::ScenePanel)) {
        std::printf("ScenePanel ABI mismatch: lib %zu, subproject %zu\n", smg::scene_panel_abi_size(), sizeof(smg::ScenePanel));
        return 1;
    }
    // GuiBase::screenshot depends on it
    if(!load<Magnum::Trade::AbstractImageConverter>("StbImageConverter")) return 1;
#ifdef SMG_SUBPROJECT_FREETYPE
    if(!load<Magnum::Text::AbstractFont>("FreeTypeFont")) return 1;
#endif
    std::printf("smg %s subproject: ok\n", SMG_VERSION_STRING);
    return 0;
}
