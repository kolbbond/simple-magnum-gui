// GUI smoke test of the installed package: a GuiBase app opens a (hidden) context, draws
// ImGui + ImPlot through the bundled headers and symbols, and writes a screenshot.
// Run as `smg_consumer_gui --smg-hidden --smg-frames 5 --smg-screenshot out.png`.
#include <smg/smg.hh>

#include <array>
#include <cstdio>
#include <exception>

namespace {

class ConsumerGui: public smg::GuiBase {
public:
    explicit ConsumerGui(const Arguments& arguments) : smg::GuiBase(arguments, config()) {
        add_callback([this]() { return draw(); });
    }

private:
    static smg::GuiConfig config() {
        smg::GuiConfig cfg;
        cfg.title = "smg consumer";
        cfg.size = Magnum::Vector2i{ 640, 480 };
        return cfg;
    }

    int draw() {
        ImGui::Begin("smg consumer");
        ImGui::Text("smg %s", SMG_VERSION_STRING);
        if(ImPlot::BeginPlot("line")) {
            ImPlot::PlotLine("y", _xs.data(), _ys.data(), static_cast<int>(_xs.size()));
            ImPlot::EndPlot();
        }
        ImGui::End();
        return 0;
    }

    std::array<float, 4> _xs{ 0.0f, 1.0f, 2.0f, 3.0f };
    std::array<float, 4> _ys{ 0.0f, 1.0f, 0.5f, 2.0f };
};

} // namespace

int main(int argc, char** argv) {
    try {
        ConsumerGui app({ argc, argv });
        return app.exec();
    } catch(const std::exception& e) {
        std::fprintf(stderr, "smg_consumer_gui: %s\n", e.what());
        return 1;
    }
}
