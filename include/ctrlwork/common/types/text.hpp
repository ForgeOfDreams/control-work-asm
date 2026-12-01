#ifndef CTRLWORK_COMMON_TEXT_TYPES_HPP
#define CTRLWORK_COMMON_TEXT_TYPES_HPP

#include "ctrlwork/common/types/base.hpp"

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace ctrlwork {

/// Неизменяемый массив байтов для ассемблерных процедур обработки текста.
struct TextView {
    const char* data;
    std::uint64_t length;
};

/// Буфер результата; поле length содержит фактическую длину после вызова процедуры.
struct MutableTextBuffer {
    char* data;
    std::uint64_t capacity;
    std::uint64_t length;
};

/// Структура счётчиков, используемая ассемблерным ядром и C++-обёрткой.
struct TextStatisticsView {
    std::uint64_t words;
    std::uint64_t sentences;
    std::uint64_t paragraphs;
};

static_assert(std::is_standard_layout_v<TextView>);
static_assert(sizeof(TextView) == 16);
static_assert(offsetof(TextView, data) == 0);
static_assert(offsetof(TextView, length) == 8);
static_assert(std::is_standard_layout_v<MutableTextBuffer>);
static_assert(sizeof(MutableTextBuffer) == 24);
static_assert(offsetof(MutableTextBuffer, data) == 0);
static_assert(offsetof(MutableTextBuffer, capacity) == 8);
static_assert(offsetof(MutableTextBuffer, length) == 16);
static_assert(std::is_standard_layout_v<TextStatisticsView>);
static_assert(sizeof(TextStatisticsView) == 24);

extern "C" {

/// Применяет повторяющийся XOR-ключ непосредственно к буферу данных.
[[nodiscard]] AsmStatus asm_text_xor(
    MutableTextBuffer* data,
    const TextView* key
    ) noexcept;

/// Схлопывает серии ASCII-пробелов/табуляций, сохраняя переводы строк.
[[nodiscard]] AsmStatus asm_text_collapse_spaces(
    const TextView* input,
    MutableTextBuffer* output
    ) noexcept;

/// Выравнивает строку; alignment: 0 — влево, 1 — вправо, 2 — по центру.
[[nodiscard]] AsmStatus asm_text_align_line(
    const TextView* input,
    MutableTextBuffer* output,
    std::uint64_t width,
    std::uint32_t alignment
    ) noexcept;

/// Вычисляет число слов, предложений и абзацев.
[[nodiscard]] AsmStatus asm_text_statistics(
    const TextView* input,
    TextStatisticsView* statistics
    ) noexcept;

} // extern "C"

} // namespace ctrlwork

#endif // CTRLWORK_COMMON_TEXT_TYPES_HPP
