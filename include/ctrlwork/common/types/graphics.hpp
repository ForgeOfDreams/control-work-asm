#ifndef CTRLWORK_COMMON_GRAPHICS_TYPES_HPP
#define CTRLWORK_COMMON_GRAPHICS_TYPES_HPP

#include <cstddef>
#include <cstdint>
#include <type_traits>

#include "ctrlwork/common/types/base.hpp"

namespace ctrlwork::graphics {

/// ABI-дескриптор растра для ассемблерных процедур; память принадлежит вызывающей стороне.
struct RasterView {
    std::uint32_t* pixels;  ///< Указатель на первый пиксель.
    std::uint64_t width;    ///< Ширина растра в пикселях.
    std::uint64_t height;   ///< Высота растра в пикселях.
    std::uint32_t color;    ///< Цвет в формате `0x00RRGGBB`.
};

/// ABI-дескриптор концов отрезка; координаты должны быть проверены вызывающей стороной.
struct LineView {
    std::int32_t x0;  ///< Координата X начала отрезка.
    std::int32_t y0;  ///< Координата Y начала отрезка.
    std::int32_t x1;  ///< Координата X конца отрезка.
    std::int32_t y1;  ///< Координата Y конца отрезка.
};

/// ABI-дескриптор эллипса.
struct EllipseView {
    std::int32_t center_x;  ///< Координата X центра.
    std::int32_t center_y;  ///< Координата Y центра.
    std::int32_t radius_x;  ///< Радиус по горизонтали.
    std::int32_t radius_y;  ///< Радиус по вертикали.
};

static_assert(std::is_standard_layout_v<RasterView>);
static_assert(sizeof(RasterView) == 32);
static_assert(offsetof(RasterView, pixels) == 0);
static_assert(offsetof(RasterView, width) == 8);
static_assert(offsetof(RasterView, height) == 16);
static_assert(offsetof(RasterView, color) == 24);
static_assert(std::is_standard_layout_v<LineView>);
static_assert(sizeof(LineView) == 16);
static_assert(offsetof(LineView, x0) == 0);
static_assert(offsetof(LineView, y0) == 4);
static_assert(offsetof(LineView, x1) == 8);
static_assert(offsetof(LineView, y1) == 12);
static_assert(std::is_standard_layout_v<EllipseView>);
static_assert(sizeof(EllipseView) == 16);
static_assert(offsetof(EllipseView, center_x) == 0);
static_assert(offsetof(EllipseView, center_y) == 4);
static_assert(offsetof(EllipseView, radius_x) == 8);
static_assert(offsetof(EllipseView, radius_y) == 12);

/// Низкоуровневые графические процедуры с C ABI.
///
/// Процедуры не выделяют память; переданные координаты и границы растра должны быть проверены.
extern "C" {

/// Рисует отрезок алгоритмом Брезенхэма.
[[nodiscard]] AsmStatus asm_graphics_draw_line(
    const RasterView* raster,
    const LineView* line
    ) noexcept;

/// Рисует контур эллипса симметричными точками.
[[nodiscard]] AsmStatus asm_graphics_draw_ellipse(
    const RasterView* raster,
    const EllipseView* ellipse
    ) noexcept;

}  // extern "C"

}  // namespace ctrlwork::graphics

#endif  // CTRLWORK_COMMON_GRAPHICS_TYPES_HPP
