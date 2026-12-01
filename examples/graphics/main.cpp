#include "ctrlwork/graphics/graphics.hpp"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <string_view>

namespace {

int failures = 0;

void expect(bool condition, std::string_view message) {
    std::cout << (condition ? "[ OK ] " : "[ERROR] ") << message << '\n';
    if (!condition) {
        ++failures;
    }
}

} // namespace

int main() {
    using ctrlwork::graphics::Canvas;
    using ctrlwork::graphics::Point;

    Canvas canvas(24, 18);
    const auto line = canvas.draw_line({1, 1}, {18, 8}, 0x00000000U);
    const auto ellipse = canvas.draw_ellipse({12, 9}, 6, 4, 0x00000000U);
    expect(line.has_value(), "Drawing a line");
    expect(ellipse.has_value(), "Drawing an ellipse");

    const auto black_pixels = std::count(canvas.pixels().begin(), canvas.pixels().end(), 0U);
    expect(black_pixels > 20, "The raster buffer contains the drawn pixels");
    const auto invalid = canvas.draw_line({-1, 0}, {3, 3});
    expect(!invalid, "Coordinates outside the canvas are rejected");

    const auto path = std::filesystem::current_path() / "ctrlwork_graphics_example.ppm";
    const auto written = canvas.write_ppm(path);
    expect(written.has_value(), "Saving the result in PPM format");
    if (written) {
        std::cout << "Image saved: " << path.string() << '\n';
    }

    std::cout << (failures == 0 ? "All checks passed\n" : "There are errors\n");
    return failures == 0 ? 0 : 1;
}
