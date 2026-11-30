// Links smg::smg from a parent build tree; the ABI check catches defines that don't propagate.
#include <smg.hh>

#include <cstdio>

int main() {
    if(smg::scene_panel_abi_size() != sizeof(smg::ScenePanel)) {
        std::printf("ScenePanel ABI mismatch: lib %zu, subproject %zu\n", smg::scene_panel_abi_size(), sizeof(smg::ScenePanel));
        return 1;
    }
    std::printf("smg %s subproject: ok\n", SMG_VERSION_STRING);
    return 0;
}
