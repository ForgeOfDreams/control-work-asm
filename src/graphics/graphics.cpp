#include "ctrlwork/graphics/graphics.hpp"

#include <algorithm>
#include <array>
#include <cerrno>
#include <fstream>
#include <limits>
#include <stdexcept>

namespace ctrlwork::graphics {
namespace {

/// Ограничивает размеры значением, представимым координатами int32_t.
[[nodiscard]] std::size_t checked_pixel_count(std::uint32_t width, std::uint32_t height) {
    constexpr auto max_coordinate =
        static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max());
    if (width == 0 || height == 0 || width > max_coordinate || height > max_coordinate) {
        throw std::invalid_argument(
            "Размеры холста должны быть положительными и помещаться в int32_t.");
    }
    const auto count = static_cast<std::uint64_t>(width) * static_cast<std::uint64_t>(height);
    if (count > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max())) {
        throw std::length_error("Размер холста превышает доступный адресуемый диапазон.");
    }
    return static_cast<std::size_t>(count);
}

}  // namespace

Canvas::Canvas(std::uint32_t width, std::uint32_t height, std::uint32_t background)
    : width_(width),
      height_(height),
      pixels_(checked_pixel_count(width, height), background & 0x00FFFFFFU) {}

void Canvas::clear(std::uint32_t color) noexcept {
    std::fill(pixels_.begin(), pixels_.end(), color & 0x00FFFFFFU);
}

bool Canvas::contains(Point point) const noexcept {
    return point.x >= 0 && point.y >= 0 && static_cast<std::uint32_t>(point.x) < width_ &&
           static_cast<std::uint32_t>(point.y) < height_;
}

std::expected<void, AsmStatus> Canvas::draw_line(Point start, Point end,
                                                 std::uint32_t color) noexcept {
    if (!contains(start) || !contains(end)) {
        return std::unexpected(AsmStatus::ERR_INVALID_ARGUMENT);
    }

    RasterView raster{pixels_.data(), width_, height_, color & 0x00FFFFFFU};
    const LineView line{start.x, start.y, end.x, end.y};
    const auto status = asm_graphics_draw_line(&raster, &line);
    if (status != AsmStatus::SUCCESS) {
        return std::unexpected(status);
    }
    return {};
}

std::expected<void, AsmStatus> Canvas::draw_ellipse(Point center, std::int32_t radius_x,
                                                    std::int32_t radius_y,
                                                    std::uint32_t color) noexcept {
    if (!contains(center) || radius_x < 0 || radius_y < 0) {
        return std::unexpected(AsmStatus::ERR_INVALID_ARGUMENT);
    }

    const auto left = static_cast<std::int64_t>(center.x) - radius_x;
    const auto right = static_cast<std::int64_t>(center.x) + radius_x;
    const auto top = static_cast<std::int64_t>(center.y) - radius_y;
    const auto bottom = static_cast<std::int64_t>(center.y) + radius_y;
    if (left < 0 || top < 0 || right >= width_ || bottom >= height_) {
        return std::unexpected(AsmStatus::ERR_INVALID_ARGUMENT);
    }

    RasterView raster{pixels_.data(), width_, height_, color & 0x00FFFFFFU};
    const EllipseView ellipse{center.x, center.y, radius_x, radius_y};
    const auto status = asm_graphics_draw_ellipse(&raster, &ellipse);
    if (status != AsmStatus::SUCCESS) {
        return std::unexpected(status);
    }
    return {};
}

std::expected<void, std::error_code> Canvas::write_ppm(const std::filesystem::path& path) const {
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) {
        return std::unexpected(std::error_code(errno == 0 ? EIO : errno, std::generic_category()));
    }

    output << "P6\n" << width_ << ' ' << height_ << "\n255\n";
    for (const std::uint32_t pixel : pixels_) {
        const std::array<unsigned char, 3> rgb{static_cast<unsigned char>((pixel >> 16U) & 0xFFU),
                                               static_cast<unsigned char>((pixel >> 8U) & 0xFFU),
                                               static_cast<unsigned char>(pixel & 0xFFU)};
        output.write(reinterpret_cast<const char*>(rgb.data()),
                     static_cast<std::streamsize>(rgb.size()));
        if (!output) {
            return std::unexpected(std::make_error_code(std::errc::io_error));
        }
    }
    output.flush();
    if (!output) {
        return std::unexpected(std::make_error_code(std::errc::io_error));
    }
    return {};
}

}  // namespace ctrlwork::graphics
