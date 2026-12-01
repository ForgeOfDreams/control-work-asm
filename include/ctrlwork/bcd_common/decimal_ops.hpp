#ifndef CTRLWORK_BCD_COMMON_DECIMAL_OPS_HPP
#define CTRLWORK_BCD_COMMON_DECIMAL_OPS_HPP

#include <algorithm>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "ctrlwork/common/types/decimal.hpp"

namespace ctrlwork::bcd::detail {

using Digits = std::vector<std::uint8_t>;

/// Модуль и знак числа в едином внутреннем представлении.
struct SignedDigits {
    Digits magnitude;
    bool negative{false};
};

/// Удаляет незначащие нули, сохраняя единственный ноль для значения 0.
inline void normalize(Digits& digits) {
    while (digits.size() > 1 && digits.back() == 0) {
        digits.pop_back();
    }
    if (digits.empty()) {
        digits.push_back(0);
    }
}

/// Сравнивает модули, представленные цифрами от младшей к старшей.
[[nodiscard]] inline int compare_magnitude(const Digits& a, const Digits& b) noexcept {
    if (a.size() != b.size()) {
        return a.size() < b.size() ? -1 : 1;
    }
    for (std::size_t i = a.size(); i > 0; --i) {
        if (a[i - 1] != b[i - 1]) {
            return a[i - 1] < b[i - 1] ? -1 : 1;
        }
    }
    return 0;
}

/// Разбирает строку десятичного числа; пробелы и разделители не допускаются.
[[nodiscard]] inline std::expected<SignedDigits, AsmStatus> parse(std::string_view text) {
    if (text.empty()) {
        return std::unexpected(AsmStatus::ERR_INVALID_FORMAT);
    }

    bool negative = false;
    std::size_t first = 0;
    if (text.front() == '-' || text.front() == '+') {
        negative = text.front() == '-';
        first = 1;
    }
    if (first == text.size()) {
        return std::unexpected(AsmStatus::ERR_INVALID_FORMAT);
    }

    Digits digits;
    digits.reserve(text.size() - first);
    for (std::size_t i = text.size(); i > first; --i) {
        const char ch = text[i - 1];
        if (ch < '0' || ch > '9') {
            return std::unexpected(AsmStatus::ERR_INVALID_FORMAT);
        }
        digits.push_back(static_cast<std::uint8_t>(ch - '0'));
    }
    normalize(digits);
    if (digits.size() == 1 && digits.front() == 0) {
        negative = false;
    }
    return SignedDigits{std::move(digits), negative};
}

/// Преобразует внутренний модуль в десятичную строку со знаком.
[[nodiscard]] inline std::string to_string(const Digits& input, bool negative) {
    Digits digits = input;
    normalize(digits);
    std::string text;
    text.reserve(digits.size() + (negative ? 1U : 0U));
    if (negative && !(digits.size() == 1 && digits.front() == 0)) {
        text.push_back('-');
    }
    for (auto it = digits.rbegin(); it != digits.rend(); ++it) {
        text.push_back(static_cast<char>('0' + *it));
    }
    return text;
}

/// Выполняет сложение модулей в ассемблерном ядре.
[[nodiscard]] inline std::expected<Digits, AsmStatus> add_magnitude(const Digits& a,
                                                                    const Digits& b) {
    Digits result(std::max(a.size(), b.size()) + 1U, 0);
    const DecimalDigitsView av{a.data(), static_cast<std::uint64_t>(a.size())};
    const DecimalDigitsView bv{b.data(), static_cast<std::uint64_t>(b.size())};
    DecimalDigitsBuffer rv{result.data(), static_cast<std::uint64_t>(result.size()), 0};
    if (const auto status = asm_decimal_add(&av, &bv, &rv); status != AsmStatus::SUCCESS) {
        return std::unexpected(status);
    }
    result.resize(static_cast<std::size_t>(rv.length));
    normalize(result);
    return result;
}

/// Выполняет вычитание модулей; вызывающая сторона гарантирует a >= b.
[[nodiscard]] inline std::expected<Digits, AsmStatus> sub_magnitude(const Digits& a,
                                                                    const Digits& b) {
    Digits result(a.size(), 0);
    const DecimalDigitsView av{a.data(), static_cast<std::uint64_t>(a.size())};
    const DecimalDigitsView bv{b.data(), static_cast<std::uint64_t>(b.size())};
    DecimalDigitsBuffer rv{result.data(), static_cast<std::uint64_t>(result.size()), 0};
    if (const auto status = asm_decimal_sub(&av, &bv, &rv); status != AsmStatus::SUCCESS) {
        return std::unexpected(status);
    }
    result.resize(static_cast<std::size_t>(rv.length));
    normalize(result);
    return result;
}

/// Выполняет умножение модулей в ассемблерном ядре.
[[nodiscard]] inline std::expected<Digits, AsmStatus> mul_magnitude(const Digits& a,
                                                                    const Digits& b) {
    Digits result(a.size() + b.size(), 0);
    const DecimalDigitsView av{a.data(), static_cast<std::uint64_t>(a.size())};
    const DecimalDigitsView bv{b.data(), static_cast<std::uint64_t>(b.size())};
    DecimalDigitsBuffer rv{result.data(), static_cast<std::uint64_t>(result.size()), 0};
    if (const auto status = asm_decimal_mul(&av, &bv, &rv); status != AsmStatus::SUCCESS) {
        return std::unexpected(status);
    }
    result.resize(static_cast<std::size_t>(rv.length));
    normalize(result);
    return result;
}

/// Выполняет деление модулей с получением частного и остатка.
[[nodiscard]] inline std::expected<std::pair<Digits, Digits>, AsmStatus> divmod_magnitude(
    const Digits& a, const Digits& b) {
    if (b.size() == 1 && b.front() == 0) {
        return std::unexpected(AsmStatus::ERR_DIV_BY_ZERO);
    }
    Digits quotient(a.size(), 0);
    Digits remainder(b.size() + 1U, 0);
    const DecimalDigitsView av{a.data(), static_cast<std::uint64_t>(a.size())};
    const DecimalDigitsView bv{b.data(), static_cast<std::uint64_t>(b.size())};
    DecimalDigitsBuffer qv{quotient.data(), static_cast<std::uint64_t>(quotient.size()), 0};
    DecimalDigitsBuffer rv{remainder.data(), static_cast<std::uint64_t>(remainder.size()), 0};
    if (const auto status = asm_decimal_divmod(&av, &bv, &qv, &rv); status != AsmStatus::SUCCESS) {
        return std::unexpected(status);
    }
    quotient.resize(static_cast<std::size_t>(qv.length));
    remainder.resize(static_cast<std::size_t>(rv.length));
    normalize(quotient);
    normalize(remainder);
    return std::pair<Digits, Digits>{std::move(quotient), std::move(remainder)};
}

/// Выполняет знаковое сложение двух чисел с заданными модулями и знаками.
[[nodiscard]] inline std::expected<SignedDigits, AsmStatus> add_signed(const Digits& a,
                                                                       bool a_negative,
                                                                       const Digits& b,
                                                                       bool b_negative) {
    if (a_negative == b_negative) {
        auto sum = add_magnitude(a, b);
        if (!sum) {
            return std::unexpected(sum.error());
        }
        const bool negative = a_negative && !(sum->size() == 1 && sum->front() == 0);
        return SignedDigits{std::move(*sum), negative};
    }

    const int order = compare_magnitude(a, b);
    if (order == 0) {
        return SignedDigits{Digits{0}, false};
    }
    if (order > 0) {
        auto difference = sub_magnitude(a, b);
        if (!difference) {
            return std::unexpected(difference.error());
        }
        const bool negative = a_negative && !(difference->size() == 1 && difference->front() == 0);
        return SignedDigits{std::move(*difference), negative};
    }
    auto difference = sub_magnitude(b, a);
    if (!difference) {
        return std::unexpected(difference.error());
    }
    const bool negative = b_negative && !(difference->size() == 1 && difference->front() == 0);
    return SignedDigits{std::move(*difference), negative};
}

/// Перемножает знаковые числа; знак нулевого результата всегда положительный.
[[nodiscard]] inline std::expected<SignedDigits, AsmStatus> mul_signed(const Digits& a,
                                                                       bool a_negative,
                                                                       const Digits& b,
                                                                       bool b_negative) {
    auto product = mul_magnitude(a, b);
    if (!product) {
        return std::unexpected(product.error());
    }
    const bool zero = product->size() == 1 && product->front() == 0;
    return SignedDigits{std::move(*product), !zero && (a_negative != b_negative)};
}

}  // namespace ctrlwork::bcd::detail

#endif  // CTRLWORK_BCD_COMMON_DECIMAL_OPS_HPP
