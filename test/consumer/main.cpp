// Headless smoke test of the installed package: umbrella header parses with only
// the exported defines, symbols link, ScenePanel's layout matches libsmg's, and
// plugins load from the prefix this was configured against (catches a relocated SDK
// silently picking up the build tree's baked-in plugin dir).
#include <smg/smg.hh>

#include <Corrade/Containers/StringView.h>
#include <Corrade/PluginManager/Manager.h>
#include <Magnum/Text/AbstractFont.h>
#include <Magnum/Trade/AbstractImporter.h>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <string>

template <class T>
int check_plugin(const char* name) {
    Corrade::PluginManager::Manager<T> manager;
    const Corrade::Containers::StringView dir = manager.pluginDirectory();
    const std::filesystem::path real = std::filesystem::weakly_canonical(std::filesystem::path{ std::string{ dir.data(), dir.size() } });
    const std::filesystem::path prefix = std::filesystem::weakly_canonical(std::filesystem::path{ SMG_CONSUMER_PREFIX });
    // by component: Corrade and CMake use '/', Windows paths '\'
    const auto mismatch = std::mismatch(prefix.begin(), prefix.end(), real.begin(), real.end());
    if(mismatch.first != prefix.end()) {
        std::printf("%s: plugin dir %s is outside %s\n", name, real.string().c_str(), SMG_CONSUMER_PREFIX);
        return 1;
    }
    if(!(manager.load(name) & Corrade::PluginManager::LoadState::Loaded)) {
        std::printf("%s: failed to load from %s\n", name, real.string().c_str());
        return 1;
    }
    return 0;
}

int main() {
    int failures = 0;

    if(smg::scene_panel_abi_size() != sizeof(smg::ScenePanel)) {
        std::printf("ScenePanel ABI mismatch: lib %zu, consumer %zu\n", smg::scene_panel_abi_size(), sizeof(smg::ScenePanel));
        ++failures;
    }

    smg::Bounds box;
    box.expand(Magnum::Vector3{ -1.0f });
    box.expand(Magnum::Vector3{ 1.0f });
    smg::Camera cam;
    cam.fit(box);
    if(!(cam.distance() > 1.0f)) {
        std::printf("Camera::fit did not move the camera back\n");
        ++failures;
    }

    failures += check_plugin<Magnum::Text::AbstractFont>("FreeTypeFont");
    failures += check_plugin<Magnum::Trade::AbstractImporter>("StbImageImporter");

    std::printf("smg %s consumer: %s\n", SMG_VERSION_STRING, failures == 0 ? "ok" : "FAILED");
    return failures == 0 ? 0 : 1;
}
