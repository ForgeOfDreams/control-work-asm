#include "ctrlwork/bcd_packed/bcd_packed.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "ctrlwork/bcd_common/decimal_ops.hpp"

namespace ctrlwork::bcd::packed {

/// Преобразует ошибку низкоуровневой процедуры в исключение объектного API.
template <class T>
[[nodiscard]] T unwrap(std::expected<T, AsmStatus>&& result) {
    if (result) {
        return std::move(*result);
    }
    if (result.error() == AsmStatus::ERR_DIV_BY_ZERO) {
        throw std::domain_error("Деление на ноль в BcdPacked.");
    }
    throw std::runtime_error("Ошибка BCD-ядра: " + std::string(to_string(result.error())));
}

BcdPacked::BcdPacked() : bytes_{0} {}

BcdPacked::BcdPacked(BcdPacked&& other) noexcept
    : bytes_(std::move(other.bytes_)),
      digit_count_(std::exchange(other.digit_count_, 1U)),
      negative_(std::exchange(other.negative_, false)) {}

BcdPacked& BcdPacked::operator=(BcdPacked&& other) noexcept {
    if (this != &other) {
        bytes_ = std::move(other.bytes_);
        digit_count_ = std::exchange(other.digit_count_, 1U);
        negative_ = std::exchange(other.negative_, false);
    }
    return *this;
}

BcdPacked::BcdPacked(std::vector<byte_type>&& decimal_digits, bool negative) {
    detail::normalize(decimal_digits);
    digit_count_ = decimal_digits.size();
    bytes_.assign((digit_count_ + 1U) / 2U, 0);
    for (std::size_t i = 0; i < digit_count_; ++i) {
        const auto digit = static_cast<byte_type>(decimal_digits[i] & 0x0FU);
        if ((i & 1U) == 0) {
            bytes_[i / 2U] = digit;
        } else {
            bytes_[i / 2U] = static_cast<byte_type>(bytes_[i / 2U] | (digit << 4U));
        }
    }
    negative_ = negative && !(digit_count_ == 1U && decimal_digits.front() == 0);
}

BcdPacked BcdPacked::from_digits(std::vector<byte_type>&& digits, bool negative) {
    return BcdPacked(std::move(digits), negative);
}

std::vector<BcdPacked::byte_type> BcdPacked::unpack_digits() const {
    std::vector<byte_type> digits(std::max<std::size_t>(digit_count_, 1U), 0);
    for (std::size_t i = 0; i < digits.size(); ++i) {
        const auto value = bytes_.empty() ? byte_type{0} : bytes_[i / 2U];
        digits[i] = static_cast<byte_type>((i & 1U) == 0 ? value & 0x0FU : value >> 4U);
    }
    detail::normalize(digits);
    return digits;
}

std::expected<BcdPacked, AsmStatus> BcdPacked::from_decimal(std::string_view decimal) {
    auto parsed = detail::parse(decimal);
    if (!parsed) {
        return std::unexpected(parsed.error());
    }
    return from_digits(std::move(parsed->magnitude), parsed->negative);
}

BcdPacked::BcdPacked(std::string_view decimal) : BcdPacked() {
    auto result = from_decimal(decimal);
    if (!result) {
        throw std::invalid_argument("Некорректная десятичная запись BcdPacked.");
    }
    *this = std::move(*result);
}

std::string BcdPacked::to_string() const { return detail::to_string(unpack_digits(), negative_); }

bool BcdPacked::is_zero() const noexcept {
    if (digit_count_ != 1U) {
        return false;
    }
    return bytes_.empty() || (bytes_.front() & 0x0FU) == 0;
}

std::expected<BcdPacked, AsmStatus> BcdPacked::try_add(const BcdPacked& other) const {
    auto left = unpack_digits();
    auto right = other.unpack_digits();
    auto result = detail::add_signed(left, negative_, right, other.negative_);
    if (!result) {
        return std::unexpected(result.error());
    }
    return from_digits(std::move(result->magnitude), result->negative);
}

std::expected<BcdPacked, AsmStatus> BcdPacked::try_sub(const BcdPacked& other) const {
    auto result =
        detail::add_signed(unpack_digits(), negative_, other.unpack_digits(), !other.negative_);
    if (!result) {
        return std::unexpected(result.error());
    }
    return from_digits(std::move(result->magnitude), result->negative);
}

std::expected<BcdPacked, AsmStatus> BcdPacked::try_mul(const BcdPacked& other) const {
    auto product =
        detail::mul_signed(unpack_digits(), negative_, other.unpack_digits(), other.negative_);
    if (!product) {
        return std::unexpected(product.error());
    }
    return from_digits(std::move(product->magnitude), product->negative);
}

std::expected<DivResult, AsmStatus> BcdPacked::try_divmod(const BcdPacked& dividend,
                                                          const BcdPacked& divisor) {
    auto parts = detail::divmod_magnitude(dividend.unpack_digits(), divisor.unpack_digits());
    if (!parts) {
        return std::unexpected(parts.error());
    }
    const bool q_negative = !parts->first.empty() &&
                            !(parts->first.size() == 1U && parts->first.front() == 0) &&
                            (dividend.negative_ != divisor.negative_);
    const bool r_negative =
        !(parts->second.size() == 1U && parts->second.front() == 0) && dividend.negative_;
    return DivResult{from_digits(std::move(parts->first), q_negative),
                     from_digits(std::move(parts->second), r_negative)};
}

BcdPacked BcdPacked::operator-() const {
    auto digits = unpack_digits();
    return from_digits(std::move(digits), !negative_ && !is_zero());
}

BcdPacked& BcdPacked::operator+=(const BcdPacked& other) { return *this = unwrap(try_add(other)); }

BcdPacked& BcdPacked::operator-=(const BcdPacked& other) { return *this = unwrap(try_sub(other)); }

BcdPacked& BcdPacked::operator*=(const BcdPacked& other) { return *this = unwrap(try_mul(other)); }

BcdPacked& BcdPacked::operator/=(const BcdPacked& other) {
    return *this = unwrap(try_divmod(*this, other)).quotient;
}

BcdPacked& BcdPacked::operator%=(const BcdPacked& other) {
    return *this = unwrap(try_divmod(*this, other)).remainder;
}

bool BcdPacked::operator==(const BcdPacked& other) const noexcept {
    return (*this <=> other) == std::strong_ordering::equal;
}

std::strong_ordering BcdPacked::operator<=>(const BcdPacked& other) const noexcept {
    if (negative_ != other.negative_) {
        return negative_ ? std::strong_ordering::less : std::strong_ordering::greater;
    }

    int magnitude_order = 0;
    if (digit_count_ != other.digit_count_) {
        magnitude_order = digit_count_ < other.digit_count_ ? -1 : 1;
    } else {
        const auto digit_at = [](const BcdPacked& value, std::size_t index) noexcept {
            if (value.bytes_.empty()) {
                return byte_type{0};
            }
            const auto byte = value.bytes_[index / 2U];
            return static_cast<byte_type>((index & 1U) == 0 ? byte & 0x0FU : byte >> 4U);
        };
        for (std::size_t i = digit_count_; i > 0; --i) {
            const auto left = digit_at(*this, i - 1U);
            const auto right = digit_at(other, i - 1U);
            if (left != right) {
                magnitude_order = left < right ? -1 : 1;
                break;
            }
        }
    }

    const int signed_order = negative_ ? -magnitude_order : magnitude_order;
    if (signed_order < 0) {
        return std::strong_ordering::less;
    }
    if (signed_order > 0) {
        return std::strong_ordering::greater;
    }
    return std::strong_ordering::equal;
}

BcdPacked operator+(const BcdPacked& a, const BcdPacked& b) { return unwrap(a.try_add(b)); }

BcdPacked operator-(const BcdPacked& a, const BcdPacked& b) { return unwrap(a.try_sub(b)); }

BcdPacked operator*(const BcdPacked& a, const BcdPacked& b) { return unwrap(a.try_mul(b)); }

BcdPacked operator/(const BcdPacked& a, const BcdPacked& b) {
    return unwrap(BcdPacked::try_divmod(a, b)).quotient;
}

BcdPacked operator%(const BcdPacked& a, const BcdPacked& b) {
    return unwrap(BcdPacked::try_divmod(a, b)).remainder;
}

}  // namespace ctrlwork::bcd::packed
