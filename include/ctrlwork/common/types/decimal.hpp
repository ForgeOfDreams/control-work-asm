#ifndef CTRLWORK_COMMON_DECIMAL_TYPES_HPP
#define CTRLWORK_COMMON_DECIMAL_TYPES_HPP

#include <cstddef>
#include <cstdint>
#include <type_traits>

#include "ctrlwork/common/types/base.hpp"

namespace ctrlwork {

/// Представление массива десятичных цифр для вызова ассемблерных процедур.
/// Цифры хранятся от младшей к старшей; допустимы только значения от 0 до 9.
struct DecimalDigitsView {
    const std::uint8_t* data;
    std::uint64_t length;
};

/// Изменяемый буфер десятичных цифр, передаваемый ассемблерному ядру.
struct DecimalDigitsBuffer {
    std::uint8_t* data;
    std::uint64_t capacity;
    std::uint64_t length;
};

static_assert(std::is_standard_layout_v<DecimalDigitsView>);
static_assert(sizeof(DecimalDigitsView) == 16);
static_assert(offsetof(DecimalDigitsView, data) == 0);
static_assert(offsetof(DecimalDigitsView, length) == 8);
static_assert(std::is_standard_layout_v<DecimalDigitsBuffer>);
static_assert(sizeof(DecimalDigitsBuffer) == 24);
static_assert(offsetof(DecimalDigitsBuffer, data) == 0);
static_assert(offsetof(DecimalDigitsBuffer, capacity) == 8);
static_assert(offsetof(DecimalDigitsBuffer, length) == 16);

/// Контракты ассемблерного десятичного арифметического ядра.
/// Процедуры не выделяют память и не выбрасывают исключения.
extern "C" {

/// Складывает два модуля; буфер результата должен иметь max(a.length, b.length) + 1 цифр.
[[nodiscard]] AsmStatus asm_decimal_add(
    const DecimalDigitsView* a,
    const DecimalDigitsView* b,
    DecimalDigitsBuffer* result
    ) noexcept;

/// Вычитает b из a при условии a >= b; буфер результата должен содержать не менее a.length цифр.
[[nodiscard]] AsmStatus asm_decimal_sub(
    const DecimalDigitsView* a,
    const DecimalDigitsView* b,
    DecimalDigitsBuffer* result
    ) noexcept;

/// Перемножает модули; буфер результата должен содержать не менее a.length + b.length цифр.
[[nodiscard]] AsmStatus asm_decimal_mul(
    const DecimalDigitsView* a,
    const DecimalDigitsView* b,
    DecimalDigitsBuffer* result
    ) noexcept;

/// Делит модуль a на модуль b; остаточному буферу нужна одна дополнительная цифра.
[[nodiscard]] AsmStatus asm_decimal_divmod(
    const DecimalDigitsView* a,
    const DecimalDigitsView* b,
    DecimalDigitsBuffer* quotient,
    DecimalDigitsBuffer* remainder
    ) noexcept;

}  // extern "C"

}  // namespace ctrlwork

#endif  // CTRLWORK_COMMON_DECIMAL_TYPES_HPP
