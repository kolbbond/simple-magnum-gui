#include "Camera.hh"
#include "SceneTypes.hh"
#include "test_util.hh"

#include <Magnum/Math/Functions.h>
#include <Magnum/Math/Vector4.h>

using smg::Bounds;
using smg::Camera;

int main() {
    Camera cam;

    // fit a unit cube: pivot at centre, looking at it, centre projects to NDC origin
    Bounds box;
    box.expand(Magnum::Vector3{ -1.0f, -1.0f, -1.0f });
    box.expand(Magnum::Vector3{ 1.0f, 1.0f, 1.0f });
    cam.fit(box);
    CHECK(smgtest::approx(cam.pivot().x(), 0.0f));
    CHECK(cam.distance() > 1.0f);

    const Magnum::Vector4 clip = cam.projection(1.0f) * cam.view() * Magnum::Vector4{ cam.pivot(), 1.0f };
    const Magnum::Vector3 ndc = clip.xyz() / clip.w();
    CHECK(smgtest::approx(ndc.x(), 0.0f));
    CHECK(smgtest::approx(ndc.y(), 0.0f));

    // a single point re-centres but keeps the distance, instead of collapsing onto the point
    Camera point_cam;
    const float default_distance = point_cam.distance();
    Bounds point;
    point.expand(Magnum::Vector3{ 2.0f, 0.0f, 0.0f });
    point_cam.fit(point);
    CHECK(smgtest::approx(point_cam.pivot().x(), 2.0f));
    CHECK(smgtest::approx(point_cam.distance(), default_distance));

    // orbit preserves distance from pivot
    const float d0 = (cam.eye() - cam.pivot()).length();
    cam.orbit(30.0f, 12.0f);
    const float d1 = (cam.eye() - cam.pivot()).length();
    CHECK(smgtest::approx(d0, d1, 1e-3f));

    // zoom: positive = closer, negative = farther
    const float before = cam.distance();
    cam.zoom(1.0f);
    CHECK(cam.distance() < before);
    cam.zoom(-2.0f);
    CHECK(cam.distance() > before);

    // pan moves the pivot
    const Magnum::Vector3 p0 = cam.pivot();
    cam.pan(10.0f, 0.0f);
    CHECK((cam.pivot() - p0).length() > 0.0f);

    // orthographic mode: the pivot still projects to the NDC origin
    cam.set_projection(Camera::Projection::Orthographic);
    CHECK(cam.projection_mode() == Camera::Projection::Orthographic);
    const Magnum::Vector4 oclip = cam.projection(1.0f) * cam.view() * Magnum::Vector4{ cam.pivot(), 1.0f };
    const Magnum::Vector3 ondc = oclip.xyz() / oclip.w();
    CHECK(smgtest::approx(ondc.x(), 0.0f));
    CHECK(smgtest::approx(ondc.y(), 0.0f));

    // ortho projection has no perspective foreshortening: w == 1
    CHECK(smgtest::approx(oclip.w(), 1.0f));

    // iso preset selects orthographic and the 2:1 dimetric pitch
    Camera iso;
    iso.iso();
    CHECK(iso.projection_mode() == Camera::Projection::Orthographic);
    // sin(atan(0.5)) ~= 0.447 -> eye elevation along the up axis for 2:1 dimetric
    const Magnum::Vector3 d = (iso.eye() - iso.pivot()).normalized();
    CHECK(smgtest::approx(d.y(), 0.4472f, 1e-2f));

    // auto clip: every corner of a big scene stays inside NDC depth after fit, zoom-out, pan, ortho zoom-in
    {
        Camera big;
        Bounds huge;
        huge.expand(Magnum::Vector3{ -800.0f, -50.0f, -1200.0f });
        huge.expand(Magnum::Vector3{ 900.0f, 60.0f, 700.0f });
        const auto all_in_depth = [&huge](const Camera& c) {
            const Magnum::Matrix4 vp = c.projection(1.0f) * c.view();
            for(int i = 0; i < 8; ++i) {
                const Magnum::Vector3 p{
                    (i & 1) ? huge.max.x() : huge.min.x(), (i & 2) ? huge.max.y() : huge.min.y(), (i & 4) ? huge.max.z() : huge.min.z()
                };
                const Magnum::Vector4 h = vp * Magnum::Vector4{ p, 1.0f };
                const float z = h.z() / h.w();
                if(h.w() <= 0.0f || z < -1.0f || z > 1.0f) return false;
            }
            return true;
        };
        big.fit(huge);
        CHECK(all_in_depth(big));
        big.zoom(-20.0f);
        CHECK(all_in_depth(big));
        big.pan(300.0f, -200.0f);
        CHECK(all_in_depth(big));
        big.set_projection(Camera::Projection::Orthographic);
        big.zoom(60.0f); // eye ends up inside the scene
        CHECK(all_in_depth(big));

        const Magnum::Vector2 r = big.clip_range();
        CHECK(r.x() < r.y());

        // manual clip overrides auto
        big.set_clip(0.5f, 50.0f);
        CHECK(!big.auto_clip());
        CHECK(smgtest::approx(big.clip_range().x(), 0.5f));
        CHECK(smgtest::approx(big.clip_range().y(), 50.0f));
    }

    // no scene bounds yet -> the manual defaults
    Camera fresh;
    CHECK(smgtest::approx(fresh.clip_range().x(), 0.05f));
    CHECK(smgtest::approx(fresh.clip_range().y(), 500.0f));

    // trackball: switching keeps the view, the model follows the cursor, no pitch clamp
    {
        Camera tb;
        Bounds unit;
        unit.expand(Magnum::Vector3{ -1.0f });
        unit.expand(Magnum::Vector3{ 1.0f });
        tb.fit(unit);
        const auto ndc_of = [&tb](const Magnum::Vector3& p) {
            const Magnum::Vector4 c = tb.projection(1.0f) * tb.view() * Magnum::Vector4{ p, 1.0f };
            return c.xyz() / c.w();
        };
        const Magnum::Vector3 eye0 = tb.eye();
        const Magnum::Vector3 probe0 = ndc_of(Magnum::Vector3{ 0.3f, -0.2f, 0.5f });
        tb.set_mode(Camera::Mode::Trackball);
        CHECK(tb.mode() == Camera::Mode::Trackball);
        CHECK((tb.eye() - eye0).length() < 1e-4f);
        CHECK((ndc_of(Magnum::Vector3{ 0.3f, -0.2f, 0.5f }) - probe0).length() < 1e-4f);

        // a point between pivot and eye moves with the drag: right, then down (screen y is down)
        const Magnum::Vector3 near_point = tb.pivot() + (tb.eye() - tb.pivot()) * 0.5f;
        const Magnum::Vector3 a0 = ndc_of(near_point);
        tb.orbit(20.0f, 0.0f);
        CHECK(ndc_of(near_point).x() > a0.x() + 0.01f);
        CHECK(smgtest::approx(ndc_of(near_point).y(), a0.y(), 1e-3f));
        const Magnum::Vector3 a1 = ndc_of(near_point);
        tb.orbit(0.0f, 20.0f);
        CHECK(ndc_of(near_point).y() < a1.y() - 0.01f);

        // past the pole and back: distance held, view stays finite
        const float d = (tb.eye() - tb.pivot()).length();
        tb.orbit(0.0f, 400.0f);
        CHECK(smgtest::approx((tb.eye() - tb.pivot()).length(), d, 1e-3f));
        CHECK(!Magnum::Math::isNan(tb.view().translation()).any());

        // roll turns about the view axis: the eye stays put
        const Magnum::Vector3 e1 = tb.eye();
        tb.roll(50.0f);
        CHECK((tb.eye() - e1).length() < 1e-4f);

        // set_view: eye along `back`, `up` points to the screen top
        tb.set_view(Magnum::Vector3::zAxis(), Magnum::Vector3::yAxis());
        CHECK(((tb.eye() - tb.pivot()).normalized() - Magnum::Vector3::zAxis()).length() < 1e-4f);
        const Magnum::Vector3 top = ndc_of(tb.pivot() + Magnum::Vector3::yAxis() * 0.5f);
        CHECK(smgtest::approx(top.x(), 0.0f, 1e-4f));
        CHECK(top.y() > 0.0f);
        // up parallel to the view direction still yields a valid basis
        tb.set_view(Magnum::Vector3::yAxis(), Magnum::Vector3::yAxis());
        CHECK(!Magnum::Math::isNan(tb.view().translation()).any());

        // back to turntable keeps the eye direction (within the pitch limit)
        tb.set_view(Magnum::Vector3{ 1.0f, 0.5f, 1.0f }.normalized(), Magnum::Vector3::yAxis());
        const Magnum::Vector3 e2 = tb.eye();
        tb.set_mode(Camera::Mode::Turntable);
        CHECK((tb.eye() - e2).length() < 1e-3f);

        // turntable ignores roll
        const Magnum::Matrix4 v = tb.view();
        tb.roll(50.0f);
        CHECK((tb.view().translation() - v.translation()).length() < 1e-6f);
    }

    TEST_RETURN();
}
