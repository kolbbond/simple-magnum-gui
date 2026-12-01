#include "Camera.hh"

#include <algorithm>
#include <cmath>

#include <Magnum/Math/Angle.h>
#include <Magnum/Math/Constants.h>
#include <Magnum/Math/Functions.h>
#include <Magnum/Math/Matrix3.h>
#include <Magnum/Math/Vector4.h>

#include "SceneTypes.hh"

namespace smg {

namespace {
constexpr float kOrbitRate = 0.01f; // radians per pixel
constexpr float kPanRate = 0.0015f; // pivot units per pixel, scaled by distance
constexpr float kZoomRate = 0.1f;
constexpr float kPitchLimit = 1.55f; // ~89 deg
constexpr float kClipPad = 1.01f; // radius slack so silhouettes don't touch the planes
constexpr float kMinNearRatio = 1e-4f; // far/near <= 1e4 keeps 24-bit depth usable
} // namespace

Camera::Camera() = default;

Magnum::Vector3 Camera::up_vector() const { return _up == UpAxis::Y ? Magnum::Vector3::yAxis() : Magnum::Vector3::zAxis(); }

Camera::Basis Camera::basis() const {
    if(_mode == Mode::Trackball) {
        return Basis{ _orient.transformVectorNormalized(Magnum::Vector3::xAxis()),
            _orient.transformVectorNormalized(Magnum::Vector3::yAxis()),
            _orient.transformVectorNormalized(Magnum::Vector3::zAxis()) };
    }
    const float cp = std::cos(_pitch);
    const float sp = std::sin(_pitch);
    // elevation along the up axis
    const Magnum::Vector3 back = _up == UpAxis::Y ? Magnum::Vector3{ cp * std::sin(_yaw), sp, cp * std::cos(_yaw) }
                                                  : Magnum::Vector3{ cp * std::sin(_yaw), cp * std::cos(_yaw), sp };
    const Magnum::Vector3 right = Magnum::Math::cross(up_vector(), back).normalized();
    return Basis{ right, Magnum::Math::cross(back, right), back };
}

Magnum::Vector3 Camera::eye() const { return _pivot + basis().back * _distance; }

Magnum::Matrix4 Camera::view() const { return Magnum::Matrix4::lookAt(eye(), _pivot, basis().up).invertedRigid(); }

void Camera::set_mode(Mode m) {
    if(m == _mode) return;
    const Basis b = basis();
    _mode = m;
    if(m == Mode::Trackball)
        set_view(b.back, b.up);
    else
        set_turntable(b.back);
}

void Camera::set_turntable(const Magnum::Vector3& back) {
    const Magnum::Vector3 d = back.normalized();
    const float elev = _up == UpAxis::Y ? d.y() : d.z();
    _pitch = std::clamp(std::asin(std::clamp(elev, -1.0f, 1.0f)), -kPitchLimit, kPitchLimit);
    _yaw = _up == UpAxis::Y ? std::atan2(d.x(), d.z()) : std::atan2(d.x(), d.y());
}

void Camera::set_view(const Magnum::Vector3& back, const Magnum::Vector3& up) {
    if(_mode == Mode::Turntable) {
        set_turntable(back);
        return;
    }
    const Magnum::Vector3 z = back.normalized();
    Magnum::Vector3 x = Magnum::Math::cross(up, z);
    // up parallel to the view direction: any perpendicular will do
    if(x.dot() < 1e-12f) x = Magnum::Math::cross(std::abs(z.x()) < 0.9f ? Magnum::Vector3::xAxis() : Magnum::Vector3::yAxis(), z);
    x = x.normalized();
    _orient = Magnum::Quaternion::fromMatrix(Magnum::Matrix3x3{ x, Magnum::Math::cross(z, x), z });
}

void Camera::set_scene_bounds(const Bounds& b) {
    if(b.empty()) {
        _scene_radius = 0.0f;
        return;
    }
    _scene_center = b.center();
    _scene_radius = b.diagonal() * 0.5f;
}

Magnum::Vector2 Camera::clip_range() const {
    if(!_auto_clip || _scene_radius <= 0.0f) return Magnum::Vector2{ _near, _far };
    const float r = _scene_radius * kClipPad;
    // view-axis depth of the scene centre; pan shifts it laterally, which doesn't change depth
    const Magnum::Vector3 e = eye();
    const float d = Magnum::Math::dot(_scene_center - e, (_pivot - e).normalized());
    // ortho depth is linear and may start behind the eye, so zooming in never near-clips
    if(_projection == Projection::Orthographic) return Magnum::Vector2{ d - r, d + r };
    const float far = std::max(d + r, 2.0f * _near); // scene behind the eye: keep near < far
    return Magnum::Vector2{ std::max(d - r, far * kMinNearRatio), far };
}

Magnum::Matrix4 Camera::projection(float aspect) const {
    const Magnum::Vector2 clip = clip_range();
    if(_projection == Projection::Orthographic) {
        // match the perspective framing at pivot depth so fit()/zoom() stay meaningful
        const float halfFov = float(Magnum::Rad{ Magnum::Deg{ _fov_deg } } * 0.5f);
        const float height = 2.0f * _distance * std::tan(halfFov);
        return Magnum::Matrix4::orthographicProjection(Magnum::Vector2{ height * aspect, height }, clip.x(), clip.y());
    }
    return Magnum::Matrix4::perspectiveProjection(Magnum::Deg{ _fov_deg }, aspect, clip.x(), clip.y());
}

void Camera::iso() {
    _projection = Projection::Orthographic;
    const Mode mode = _mode;
    _mode = Mode::Turntable;
    _yaw = float(Magnum::Constants::piHalf()) * 0.5f; // 45 deg
    _pitch = std::atan(0.5f); // ~26.57 deg, 2:1 dimetric
    set_mode(mode);
}

Camera::Ray Camera::unproject(const Magnum::Vector2& screen_px, const Magnum::Vector2& viewport_px) const {
    const float aspect = viewport_px.y() > 0.0f ? viewport_px.x() / viewport_px.y() : 1.0f;
    // pixel -> NDC; flip Y because the screen origin is top-left
    const float ndcx = 2.0f * screen_px.x() / viewport_px.x() - 1.0f;
    const float ndcy = 1.0f - 2.0f * screen_px.y() / viewport_px.y();
    const Magnum::Matrix4 invVP = (projection(aspect) * view()).inverted();

    const Magnum::Vector4 n = invVP * Magnum::Vector4{ ndcx, ndcy, -1.0f, 1.0f };
    const Magnum::Vector4 f = invVP * Magnum::Vector4{ ndcx, ndcy, 1.0f, 1.0f };
    const Magnum::Vector3 np = n.xyz() / n.w();
    const Magnum::Vector3 fp = f.xyz() / f.w();
    return Ray{ np, (fp - np).normalized() };
}

void Camera::orbit(float dx, float dy) {
    if(_mode == Mode::Turntable) {
        _yaw += dx * kOrbitRate;
        _pitch = std::clamp(_pitch - dy * kOrbitRate, -kPitchLimit, kPitchLimit);
        return;
    }
    // the model turns about screen-up by dx and screen-right by dy (y down), so the camera turns back
    const Magnum::Vector3 axis{ dy, dx, 0.0f };
    const float len = axis.length();
    if(len <= 0.0f) return;
    _orient = (_orient * Magnum::Quaternion::rotation(Magnum::Rad{ -len * kOrbitRate }, axis / len)).normalized();
}

void Camera::roll(float dx) {
    if(_mode == Mode::Turntable) return;
    _orient = (_orient * Magnum::Quaternion::rotation(Magnum::Rad{ dx * kOrbitRate }, Magnum::Vector3::zAxis())).normalized();
}

void Camera::pan(float dx, float dy) {
    const Basis b = basis();
    const float scale = kPanRate * _distance;
    _pivot += (-dx * b.right + dy * b.up) * scale;
}

void Camera::zoom(float delta) {
    _distance *= std::exp(-delta * kZoomRate);
    _distance = std::max(_distance, 1e-3f);
}

void Camera::fit(const Bounds& b, float margin) {
    if(b.empty()) return;
    set_scene_bounds(b);
    _pivot = b.center();
    // a single point has no extent to frame; keep the current distance
    if(b.diagonal() <= 0.0f) return;
    const float radius = b.diagonal() * 0.5f;
    const float halfFov = float(Magnum::Rad{ Magnum::Deg{ _fov_deg } } * 0.5f);
    _distance = (radius * margin) / std::tan(halfFov);
}

} // namespace smg
