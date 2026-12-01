#ifndef CTRLWORK_BCD_UNPACKED_BCD_UNPACKED_HPP
#define CTRLWORK_BCD_UNPACKED_BCD_UNPACKED_HPP

#include <compare>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "ctrlwork/bcd_unpacked/export.h"
#include "ctrlwork/common/types/decimal.hpp"

namespace ctrlwork::bcd::unpacked {

struct DivResult;

/// Знаковое целое в формате неупакованного двоично-десятичного кода (ДДК).
///
/// Каждая цифра модуля занимает отдельный байт и хранится в диапазоне `0..9`.
/// Цифры размещены от младшей к старшей, знак хранится отдельно от модуля.
class CTRLWORK_BCD_UNPACKED_EXPORT BcdUnpacked {
   public:
    using digit_type = std::uint8_t;

    /// Создаёт число, равное нулю.
    BcdUnpacked() = default;

    BcdUnpacked(const BcdUnpacked&) = default;
    BcdUnpacked& operator=(const BcdUnpacked&) = default;

    /// Перемещает представление; источник остаётся допустимым нулевым объектом.
    BcdUnpacked(BcdUnpacked&& other) noexcept;

    /// Перемещает представление; источник остаётся допустимым нулевым объектом.
    BcdUnpacked& operator=(BcdUnpacked&& other) noexcept;

    /// Разбирает десятичную запись с необязательным знаком.
    /// \throws std::invalid_argument Если строка не соответствует формату `[+-]?[0-9]+`.
    explicit BcdUnpacked(std::string_view decimal);

    /// Разбирает десятичную запись без исключений.
    /// \return Число либо `ERR_INVALID_FORMAT`, если строка содержит недопустимые символы.
    [[nodiscard]] static std::expected<BcdUnpacked, AsmStatus> from_decimal(
        std::string_view decimal
        );

    /// Возвращает десятичную запись числа со знаком при необходимости.
    [[nodiscard]] std::string to_string() const;

    /// Проверяет, равно ли число нулю.
    [[nodiscard]] bool is_zero() const noexcept;

    /// Проверяет, отрицательно ли число.
    [[nodiscard]] bool is_negative() const noexcept { return negative_; }

    /// Возвращает число десятичных цифр без учёта знака.
    [[nodiscard]] std::size_t digit_count() const noexcept {
        return digits_.empty() ? 1U : digits_.size();
    }

    /// Предоставляет неизменяемый диапазон цифр от младшей к старшей.
    [[nodiscard]] std::span<const digit_type> digits() const noexcept { return digits_; }

    /// Складывает два числа без исключений.
    [[nodiscard]] std::expected<BcdUnpacked, AsmStatus> try_add(const BcdUnpacked& other) const;

    /// Вычитает правый операнд без исключений.
    [[nodiscard]] std::expected<BcdUnpacked, AsmStatus> try_sub(const BcdUnpacked& other) const;

    /// Умножает числа без исключений.
    [[nodiscard]] std::expected<BcdUnpacked, AsmStatus> try_mul(const BcdUnpacked& other) const;

    /// Возвращает частное и остаток; частное усекается к нулю.
    /// \return `ERR_DIV_BY_ZERO`, если делитель равен нулю.
    [[nodiscard]] static std::expected<DivResult, AsmStatus> try_divmod(
        const BcdUnpacked& dividend,
        const BcdUnpacked& divisor
        );

    /// Меняет знак ненулевого числа.
    [[nodiscard]] BcdUnpacked operator-() const;

    /// Прибавляет число к текущему значению.
    BcdUnpacked& operator+=(const BcdUnpacked& other);

    /// Вычитает число из текущего значения.
    BcdUnpacked& operator-=(const BcdUnpacked& other);

    /// Умножает текущее значение на число.
    BcdUnpacked& operator*=(const BcdUnpacked& other);

    /// Делит текущее значение с усечением частного к нулю.
    /// \throws std::domain_error Если делитель равен нулю.
    BcdUnpacked& operator/=(const BcdUnpacked& other);

    /// Заменяет текущее значение остатком от деления.
    /// \throws std::domain_error Если делитель равен нулю.
    BcdUnpacked& operator%=(const BcdUnpacked& other);

    /// Сравнивает нормализованные внутренние представления.
    [[nodiscard]] bool operator==(const BcdUnpacked& other) const noexcept;

    /// Сравнивает числа с учётом знака и модуля.
    [[nodiscard]] std::strong_ordering operator<=>(const BcdUnpacked& other) const noexcept;

   private:
    /// Создаёт объект из нормализованного модуля и знака.
    BcdUnpacked(std::vector<digit_type>&& digits, bool negative);

    /// Создаёт объект из массива цифр и нормализует знак нуля.
    [[nodiscard]] static BcdUnpacked from_digits(std::vector<digit_type>&& digits, bool negative);

    std::vector<digit_type> digits_{0};  ///< Модуль от младшей цифры к старшей.
    bool negative_{false};               ///< Признак отрицательного значения, кроме нуля.
};

/// Частное и остаток от деления с усечением частного к нулю.
struct DivResult {
    BcdUnpacked quotient;   ///< Частное; знак равен XOR знаков операндов, если частное ненулевое.
    BcdUnpacked remainder;  ///< Ненулевой остаток имеет знак делимого.
};

/// Складывает два числа.
[[nodiscard]] CTRLWORK_BCD_UNPACKED_EXPORT BcdUnpacked operator+(
    const BcdUnpacked& a,
    const BcdUnpacked& b
    );

/// Вычитает правый операнд из левого.
[[nodiscard]] CTRLWORK_BCD_UNPACKED_EXPORT BcdUnpacked operator-(
    const BcdUnpacked& a,
    const BcdUnpacked& b
    );

/// Умножает числа.
[[nodiscard]] CTRLWORK_BCD_UNPACKED_EXPORT BcdUnpacked operator*(
    const BcdUnpacked& a,
    const BcdUnpacked& b
    );

/// Делит числа с усечением частного к нулю.
/// \throws std::domain_error Если делитель равен нулю.
[[nodiscard]] CTRLWORK_BCD_UNPACKED_EXPORT BcdUnpacked operator/(
    const BcdUnpacked& a,
    const BcdUnpacked& b
    );

/// Возвращает остаток; ненулевой остаток имеет знак делимого.
/// \throws std::domain_error Если делитель равен нулю.
[[nodiscard]] CTRLWORK_BCD_UNPACKED_EXPORT BcdUnpacked operator%(
    const BcdUnpacked& a,
    const BcdUnpacked& b
    );

}  // namespace ctrlwork::bcd::unpacked

#endif  // CTRLWORK_BCD_UNPACKED_BCD_UNPACKED_HPP
