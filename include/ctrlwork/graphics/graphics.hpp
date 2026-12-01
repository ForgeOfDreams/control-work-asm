#ifndef CTRLWORK_GRAPHICS_GRAPHICS_HPP
#define CTRLWORK_GRAPHICS_GRAPHICS_HPP

#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <span>
#include <system_error>
#include <vector>

#include "ctrlwork/common/types/graphics.hpp"
#include "ctrlwork/graphics/export.h"

namespace ctrlwork::graphics {

/// Двумерная точка с целочисленными координатами.
struct Point {
    std::int32_t x{0};
    std::int32_t y{0};
};

/// Растровый холст RGB; цвет задаётся в формате `0x00RRGGBB`.
/// Пиксели хранятся непрерывно в построчном порядке.
class CTRLWORK_GRAPHICS_EXPORT Canvas {
   public:
    /// Создаёт холст с заданным цветом фона.
    /// \throws std::invalid_argument Если ширина или высота равна нулю либо превышает допустимый
    /// диапазон.
    /// \throws std::length_error Если число пикселей не представимо типом `size_t`.
    Canvas(std::uint32_t width, std::uint32_t height, std::uint32_t background = 0x00FFFFFFU);

    /// Возвращает ширину холста в пикселях.
    [[nodiscard]] std::uint32_t width() const noexcept { return width_; }
    /// Возвращает высоту холста в пикселях.
    [[nodiscard]] std::uint32_t height() const noexcept { return height_; }
    /// Предоставляет неизменяемый диапазон пикселей в построчном порядке.
    [[nodiscard]] std::span<const std::uint32_t> pixels() const noexcept { return pixels_; }

    /// Очищает холст указанным цветом.
    void clear(std::uint32_t color = 0x00FFFFFFU) noexcept;

    /// Рисует отрезок алгоритмом Брезенхэма.
    /// Возвращает `ERR_INVALID_ARGUMENT`, если любая конечная точка вне холста.
    [[nodiscard]] std::expected<void, AsmStatus> draw_line(
        Point start,
        Point end,
        std::uint32_t color = 0x00000000U
        ) noexcept;

    /// Рисует контур эллипса. Центр и весь эллипс должны находиться внутри холста; радиусы
    /// неотрицательны.
    [[nodiscard]] std::expected<void, AsmStatus> draw_ellipse(
        Point center,
        std::int32_t radius_x,
        std::int32_t radius_y,
        std::uint32_t color = 0x00000000U
        ) noexcept;

    /// Сохраняет холст в двоичный PPM (P6).
    /// Возвращает код ошибки ввода-вывода при невозможности создать или записать файл.
    [[nodiscard]] std::expected<void, std::error_code> write_ppm(
        const std::filesystem::path& path
        ) const;

   private:
    [[nodiscard]] bool contains(Point point) const noexcept;

    std::uint32_t width_;
    std::uint32_t height_;
    std::vector<std::uint32_t> pixels_;
};

}  // namespace ctrlwork::graphics

#endif  // CTRLWORK_GRAPHICS_GRAPHICS_HPP
