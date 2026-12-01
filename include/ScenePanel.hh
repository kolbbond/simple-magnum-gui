// embeddable 3D scene viewport: renders a retained scene into an ImGui window
#pragma once

#include <cassert>
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

#include <Magnum/GL/Framebuffer.h>
#include <Magnum/GL/Renderbuffer.h>
#include <Magnum/GL/Texture.h>
#include <Magnum/Math/Range.h>
#include <Magnum/Magnum.h>
#include <Magnum/Math/Color.h>
#include <Magnum/Math/Matrix4.h>

#include "Camera.hh"
#include "IsoGrid.hh"
#include "Mesh.hh"
#include "SceneTypes.hh"
#include "SpriteSheet.hh"
#include "SpriteTypes.hh"

namespace bloom {
class BloomRenderer;
}

namespace smg {

class SpriteRenderer;
class SectionPhongGL;
class SectionVertexColorGL;

// clips away the half-space the normal points into: kept where dot(normalize(normal), p) <= offset
struct SectionPlane {
    Magnum::Vector3 normal{ 1.0f, 0.0f, 0.0f };
    float offset{ 0.0f };
    bool enabled{ false };
    Magnum::Color3 cap_color{ 0.85f, 0.35f, 0.25f }; // exposed interior (back faces)

    // world-space plane equation; (0,0,0,-1) when disabled or degenerate, which keeps everything
    [[nodiscard]] Magnum::Vector4 equation() const;
};

typedef std::shared_ptr<class ScenePanel> ShScenePanelPr;

class ScenePanel {
public:
    struct Object {
        ShMeshPr mesh;
        Magnum::Matrix4 transform;
        Magnum::Color3 color{ 1.0f };
        bool wireframe{ false };
        bool visible{ true };
    };

    ScenePanel();
    static ShScenePanelPr create();

    std::size_t add(ShMeshPr mesh, const Magnum::Matrix4& transform = {}, const Magnum::Color3& color = Magnum::Color3{ 1.0f });
    std::size_t add_cube(const Magnum::Matrix4& transform = {}, const Magnum::Color3& color = Magnum::Color3{ 1.0f });
    std::size_t add_sphere(const Magnum::Matrix4& transform = {}, const Magnum::Color3& color = Magnum::Color3{ 1.0f });
    std::size_t add_plane(const Magnum::Matrix4& transform = {}, const Magnum::Color3& color = Magnum::Color3{ 1.0f });
    std::size_t add_grid(const Magnum::Matrix4& transform = {}, const Magnum::Color3& color = Magnum::Color3{ 0.4f });
    std::size_t add_axes(float scale = 1.0f, const Magnum::Matrix4& transform = {});

    std::size_t add_sprite(ShSpriteSheetPr sheet, int frame, const Magnum::Vector3& position, const SpriteParams& params = {});
    // handles are indices; add_sprite()/clear() invalidate previously returned references
    [[nodiscard]] Sprite& sprite(std::size_t handle) {
        assert(handle < _sprites.size());
        return _sprites[handle];
    }
    [[nodiscard]] const Sprite& sprite(std::size_t handle) const {
        assert(handle < _sprites.size());
        return _sprites[handle];
    }

    // ground-plane point / iso-grid cell under the mouse (valid only after draw())
    [[nodiscard]] std::optional<Magnum::Vector3> cursor_world() const;
    [[nodiscard]] std::optional<Magnum::Vector2i> tile_under_cursor(const IsoGrid& grid) const;

    void clear();
    // handles are indices; add*()/clear() invalidate previously returned references
    [[nodiscard]] Object& object(std::size_t handle) {
        assert(handle < _objects.size());
        return _objects[handle];
    }
    [[nodiscard]] const Object& object(std::size_t handle) const {
        assert(handle < _objects.size());
        return _objects[handle];
    }
    [[nodiscard]] std::size_t object_count() const { return _objects.size(); }
    [[nodiscard]] Camera& camera() { return _camera; }
    [[nodiscard]] const Camera& camera() const { return _camera; }
    [[nodiscard]] LightProperties& light() { return _light; }
    [[nodiscard]] const LightProperties& light() const { return _light; }
    [[nodiscard]] SectionPlane& section() { return _section; }
    [[nodiscard]] const SectionPlane& section() const { return _section; }
    void fit();
    [[nodiscard]] Bounds scene_bounds() const; // world AABB of visible objects + sprites
    // where the scene image was last drawn, ImGui screen coordinates (y down); for overlays and cropped screenshots
    [[nodiscard]] Magnum::Range2D image_rect() const { return Magnum::Range2D::fromSize(_image_min, Magnum::Vector2{ _fbo_size }); }

    // bloom is a desktop-only post-pass; these are always callable and simply
    // have no visual effect where it is unavailable
    [[nodiscard]] static constexpr bool bloom_available() {
#ifdef SMG_WITH_BLOOM
        return true;
#else
        return false;
#endif
    }
    void set_bloom_enabled(bool enabled) { _bloom_enabled = enabled; }
    [[nodiscard]] bool bloom_enabled() const { return _bloom_enabled; }
    void set_bloom_strength(float strength); // clamped to [0, 1]
    [[nodiscard]] float bloom_strength() const { return _bloom_strength; }
    void set_bloom_radius(float radius); // clamped to [0.001, 0.02]
    [[nodiscard]] float bloom_radius() const { return _bloom_radius; }
    // only colour brighter than this (max channel, 0..1 scene units) glows; clamped to [0, 1]
    void set_bloom_threshold(float threshold);
    [[nodiscard]] float bloom_threshold() const { return _bloom_threshold; }

    void draw(const char* title, const Magnum::Vector2i& size = Magnum::Vector2i{ 640, 480 });

protected:
    void ensure_gl();
    void ensure_fbo(const Magnum::Vector2i& size);
    void render_scene(const Magnum::Vector2i& size);

    std::vector<Object> _objects;
    Camera _camera;
    LightProperties _light;
    bool _fitted{ false };

    std::vector<Sprite> _sprites;
    std::shared_ptr<SpriteRenderer> _sprite_renderer;
    mutable Magnum::Vector2 _image_min{ 0.0f, 0.0f }; // last drawn image top-left, screen px

    void handle_input(const Magnum::Vector2& image_size);
    void draw_section_controls();

    SectionPlane _section;

    bool _gl_ready{ false };
    Magnum::Vector2i _fbo_size{ 0, 0 };
    std::shared_ptr<SectionPhongGL> _phong;
    std::shared_ptr<SectionVertexColorGL> _vcolor;
    Magnum::GL::Texture2D _color{ Magnum::NoCreate };
    Magnum::GL::Renderbuffer _depth{ Magnum::NoCreate };
    Magnum::GL::Framebuffer _fbo{ Magnum::NoCreate };

    bool _use_msaa{ true };
    int _samples{ 4 };
    Magnum::GL::Renderbuffer _colorMsaa{ Magnum::NoCreate };
    Magnum::GL::Renderbuffer _depthMsaa{ Magnum::NoCreate };
    Magnum::GL::Framebuffer _msaaFbo{ Magnum::NoCreate };

    // bloom state is unconditional: sizeof(ScenePanel) must not depend on
    // SMG_WITH_BLOOM, or a consumer TU built without it corrupts the object.
    // Inert where bloom is unavailable -- _bloom stays null and nothing binds.
    bool _bloom_enabled{ true };
    float _bloom_strength{ 0.3f };
    float _bloom_radius{ 0.005f };
    float _bloom_threshold{ 0.8f };
    std::shared_ptr<bloom::BloomRenderer> _bloom;
    Magnum::GL::Texture2D _postColor{ Magnum::NoCreate };
    Magnum::GL::Framebuffer _postFbo{ Magnum::NoCreate };

#ifdef SMG_WITH_BLOOM
    // scene -> bloom -> _postFbo -> ImGui
    Magnum::GL::Texture2D& bloom_pass(const Magnum::Vector2i& size);
#endif
};

// sizeof(ScenePanel) as libsmg was compiled; compare against a consumer TU's own
// sizeof to catch layout divergence from mismatched PUBLIC defines
[[nodiscard]] std::size_t scene_panel_abi_size();

} // namespace smg
