#ifndef CTRLWORK_BCD_PACKED_BCD_PACKED_HPP
#define CTRLWORK_BCD_PACKED_BCD_PACKED_HPP

#include <compare>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "ctrlwork/bcd_packed/export.h"
#include "ctrlwork/common/types/decimal.hpp"

namespace ctrlwork::bcd::packed {

struct DivResult;

/// Знаковое целое в формате упакованного двоично-десятичного кода (ДДК).
///
/// Две десятичные цифры занимают один байт: младшая цифра находится в младшей
/// тетраде, старшая — в старшей. Байты расположены от младших разрядов к старшим.
/// Знак хранится отдельно от массива цифр; у нулевого значения знак всегда положительный.
class CTRLWORK_BCD_PACKED_EXPORT BcdPacked {
   public:
    using byte_type = std::uint8_t;

    /// Создаёт число, равное нулю.
    BcdPacked();

    BcdPacked(const BcdPacked&) = default;
    BcdPacked& operator=(const BcdPacked&) = default;

    /// Перемещает представление; источник становится допустимым нулевым объектом.
    BcdPacked(BcdPacked&& other) noexcept;

    /// Перемещает представление; источник становится допустимым нулевым объектом.
    BcdPacked& operator=(BcdPacked&& other) noexcept;

    /// Разбирает десятичную запись с необязательным знаком.
    /// \throws std::invalid_argument Если строка не соответствует формату `[+-]?[0-9]+`.
    explicit BcdPacked(std::string_view decimal);

    /// Разбирает десятичную запись без исключений.
    /// \return Число либо `ERR_INVALID_FORMAT`, если строка содержит недопустимые символы.
    [[nodiscard]] static std::expected<BcdPacked, AsmStatus> from_decimal(std::string_view decimal);

    /// Возвращает десятичную запись числа со знаком при необходимости.
    [[nodiscard]] std::string to_string() const;

    /// Проверяет, равно ли число нулю.
    [[nodiscard]] bool is_zero() const noexcept;

    /// Проверяет, отрицательно ли число.
    [[nodiscard]] bool is_negative() const noexcept { return negative_; }

    /// Возвращает число десятичных цифр без учёта знака.
    [[nodiscard]] std::size_t digit_count() const noexcept { return digit_count_; }

    /// Предоставляет неизменяемый диапазон упакованных байтов.
    [[nodiscard]] std::span<const byte_type> packed_bytes() const noexcept { return bytes_; }

    /// Складывает два числа без исключений.
    [[nodiscard]] std::expected<BcdPacked, AsmStatus> try_add(const BcdPacked& other) const;

    /// Вычитает правый операнд без исключений.
    [[nodiscard]] std::expected<BcdPacked, AsmStatus> try_sub(const BcdPacked& other) const;

    /// Умножает числа без исключений.
    [[nodiscard]] std::expected<BcdPacked, AsmStatus> try_mul(const BcdPacked& other) const;

    /// Возвращает частное и остаток; частное усекается к нулю.
    /// \return `ERR_DIV_BY_ZERO`, если делитель равен нулю.
    [[nodiscard]] static std::expected<DivResult, AsmStatus> try_divmod(
        const BcdPacked& dividend,
        const BcdPacked& divisor
        );

    /// Меняет знак ненулевого числа.
    [[nodiscard]] BcdPacked operator-() const;

    /// Прибавляет число к текущему значению.
    BcdPacked& operator+=(const BcdPacked& other);

    /// Вычитает число из текущего значения.
    BcdPacked& operator-=(const BcdPacked& other);

    /// Умножает текущее значение на число.
    BcdPacked& operator*=(const BcdPacked& other);

    /// Делит текущее значение с усечением частного к нулю.
    /// \throws std::domain_error Если делитель равен нулю.
    BcdPacked& operator/=(const BcdPacked& other);

    /// Заменяет текущее значение остатком от деления.
    /// \throws std::domain_error Если делитель равен нулю.
    BcdPacked& operator%=(const BcdPacked& other);

    /// Сравнивает нормализованные внутренние представления.
    [[nodiscard]] bool operator==(const BcdPacked& other) const noexcept;

    /// Сравнивает числа с учётом знака и модуля.
    [[nodiscard]] std::strong_ordering operator<=>(const BcdPacked& other) const noexcept;

   private:
    /// Создаёт объект из нормализованных цифр модуля и знака.
    BcdPacked(std::vector<byte_type>&& decimal_digits, bool negative);

    /// Преобразует упакованные цифры в массив цифр от младшей к старшей.
    [[nodiscard]] std::vector<byte_type> unpack_digits() const;

    /// Создаёт объект из массива цифр модуля и нормализует знак нуля.
    [[nodiscard]] static BcdPacked from_digits(std::vector<byte_type>&& digits, bool negative);

    std::vector<byte_type> bytes_;  ///< Упакованные цифры в порядке от младшей к старшей.
    std::size_t digit_count_{1};    ///< Число десятичных позиций; для нуля равно единице.
    bool negative_{false};          ///< Признак отрицательного значения, кроме нуля.
};

/// Частное и остаток от деления с усечением частного к нулю.
struct DivResult {
    BcdPacked quotient;   ///< Частное; знак равен XOR знаков операндов, если частное ненулевое.
    BcdPacked remainder;  ///< Ненулевой остаток имеет знак делимого.
};

/// Складывает два числа.
[[nodiscard]] CTRLWORK_BCD_PACKED_EXPORT BcdPacked operator+(const BcdPacked& a,
                                                             const BcdPacked& b);

/// Вычитает правый операнд из левого.
[[nodiscard]] CTRLWORK_BCD_PACKED_EXPORT BcdPacked operator-(const BcdPacked& a,
                                                             const BcdPacked& b);

/// Умножает числа.
[[nodiscard]] CTRLWORK_BCD_PACKED_EXPORT BcdPacked operator*(const BcdPacked& a,
                                                             const BcdPacked& b);

/// Делит числа с усечением частного к нулю.
/// \throws std::domain_error Если делитель равен нулю.
[[nodiscard]] CTRLWORK_BCD_PACKED_EXPORT BcdPacked operator/(const BcdPacked& a,
                                                             const BcdPacked& b);

/// Возвращает остаток; ненулевой остаток имеет знак делимого.
/// \throws std::domain_error Если делитель равен нулю.
[[nodiscard]] CTRLWORK_BCD_PACKED_EXPORT BcdPacked operator%(const BcdPacked& a,
                                                             const BcdPacked& b);

}  // namespace ctrlwork::bcd::packed

#endif  // CTRLWORK_BCD_PACKED_BCD_PACKED_HPP
