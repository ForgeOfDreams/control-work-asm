#include "ctrlwork/bcd_unpacked/bcd_unpacked.hpp"

#include <stdexcept>
#include <utility>

#include "ctrlwork/bcd_common/decimal_ops.hpp"

namespace ctrlwork::bcd::unpacked {


using detail::Digits;

/// Преобразует ошибку низкоуровневой процедуры в исключение объектного API.
template <class T>
[[nodiscard]] T unwrap(std::expected<T, AsmStatus>&& result) {
    if (result) {
        return std::move(*result);
    }
    if (result.error() == AsmStatus::ERR_DIV_BY_ZERO) {
        throw std::domain_error("Деление на ноль в BcdUnpacked.");
    }
    throw std::runtime_error("Ошибка BCD-ядра: " + std::string(to_string(result.error())));
}

BcdUnpacked::BcdUnpacked(BcdUnpacked&& other) noexcept
    : digits_(std::move(other.digits_)), negative_(std::exchange(other.negative_, false)) {
    other.digits_.clear();
}

BcdUnpacked& BcdUnpacked::operator=(BcdUnpacked&& other) noexcept {
    if (this != &other) {
        digits_ = std::move(other.digits_);
        negative_ = std::exchange(other.negative_, false);
        other.digits_.clear();
    }
    return *this;
}

BcdUnpacked::BcdUnpacked(std::vector<digit_type>&& digits, bool negative)
    : digits_(std::move(digits)), negative_(negative) {
    detail::normalize(digits_);
    if (digits_.size() == 1U && digits_.front() == 0) {
        negative_ = false;
    }
}

BcdUnpacked BcdUnpacked::from_digits(std::vector<digit_type>&& digits, bool negative) {
    return BcdUnpacked(std::move(digits), negative);
}

std::expected<BcdUnpacked, AsmStatus> BcdUnpacked::from_decimal(std::string_view decimal) {
    auto parsed = detail::parse(decimal);
    if (!parsed) {
        return std::unexpected(parsed.error());
    }
    return from_digits(std::move(parsed->magnitude), parsed->negative);
}

BcdUnpacked::BcdUnpacked(std::string_view decimal) {
    auto result = from_decimal(decimal);
    if (!result) {
        throw std::invalid_argument("Некорректная десятичная запись BcdUnpacked.");
    }
    *this = std::move(*result);
}

std::string BcdUnpacked::to_string() const { return detail::to_string(digits_, negative_); }

bool BcdUnpacked::is_zero() const noexcept {
    return digits_.empty() || (digits_.size() == 1U && digits_.front() == 0);
}

std::expected<BcdUnpacked, AsmStatus> BcdUnpacked::try_add(const BcdUnpacked& other) const {
    auto left = digits_.empty() ? Digits{0} : Digits(digits_.begin(), digits_.end());
    auto right =
        other.digits_.empty() ? Digits{0} : Digits(other.digits_.begin(), other.digits_.end());
    auto result = detail::add_signed(left, negative_, right, other.negative_);
    if (!result) {
        return std::unexpected(result.error());
    }
    return from_digits(std::move(result->magnitude), result->negative);
}

std::expected<BcdUnpacked, AsmStatus> BcdUnpacked::try_sub(const BcdUnpacked& other) const {
    auto left = digits_.empty() ? Digits{0} : Digits(digits_.begin(), digits_.end());
    auto right =
        other.digits_.empty() ? Digits{0} : Digits(other.digits_.begin(), other.digits_.end());
    auto result = detail::add_signed(left, negative_, right, !other.negative_);
    if (!result) {
        return std::unexpected(result.error());
    }
    return from_digits(std::move(result->magnitude), result->negative);
}

std::expected<BcdUnpacked, AsmStatus> BcdUnpacked::try_mul(const BcdUnpacked& other) const {
    auto left = digits_.empty() ? Digits{0} : Digits(digits_.begin(), digits_.end());
    auto right =
        other.digits_.empty() ? Digits{0} : Digits(other.digits_.begin(), other.digits_.end());
    auto product = detail::mul_signed(left, negative_, right, other.negative_);
    if (!product) {
        return std::unexpected(product.error());
    }
    return from_digits(std::move(product->magnitude), product->negative);
}

std::expected<DivResult, AsmStatus> BcdUnpacked::try_divmod(const BcdUnpacked& dividend,
                                                            const BcdUnpacked& divisor) {
    const Digits dividend_digits = dividend.digits_.empty()
                                       ? Digits{0}
                                       : Digits(dividend.digits_.begin(), dividend.digits_.end());
    const Digits divisor_digits = divisor.digits_.empty()
                                      ? Digits{0}
                                      : Digits(divisor.digits_.begin(), divisor.digits_.end());
    auto parts = detail::divmod_magnitude(dividend_digits, divisor_digits);
    if (!parts) {
        return std::unexpected(parts.error());
    }
    const bool quotient_zero = parts->first.size() == 1U && parts->first.front() == 0;
    const bool remainder_zero = parts->second.size() == 1U && parts->second.front() == 0;
    return DivResult{from_digits(std::move(parts->first),
                                 !quotient_zero && (dividend.negative_ != divisor.negative_)),
                     from_digits(std::move(parts->second), !remainder_zero && dividend.negative_)};
}

BcdUnpacked BcdUnpacked::operator-() const {
    return from_digits(Digits(digits_.begin(), digits_.end()), !negative_ && !is_zero());
}

BcdUnpacked& BcdUnpacked::operator+=(const BcdUnpacked& other) {
    return *this = unwrap(try_add(other));
}

BcdUnpacked& BcdUnpacked::operator-=(const BcdUnpacked& other) {
    return *this = unwrap(try_sub(other));
}

BcdUnpacked& BcdUnpacked::operator*=(const BcdUnpacked& other) {
    return *this = unwrap(try_mul(other));
}

BcdUnpacked& BcdUnpacked::operator/=(const BcdUnpacked& other) {
    return *this = unwrap(try_divmod(*this, other)).quotient;
}

BcdUnpacked& BcdUnpacked::operator%=(const BcdUnpacked& other) {
    return *this = unwrap(try_divmod(*this, other)).remainder;
}

bool BcdUnpacked::operator==(const BcdUnpacked& other) const noexcept {
    return (*this <=> other) == std::strong_ordering::equal;
}

std::strong_ordering BcdUnpacked::operator<=>(const BcdUnpacked& other) const noexcept {
    if (negative_ != other.negative_) {
        return negative_ ? std::strong_ordering::less : std::strong_ordering::greater;
    }

    const std::size_t left_size = digits_.empty() ? 1U : digits_.size();
    const std::size_t right_size = other.digits_.empty() ? 1U : other.digits_.size();
    int magnitude_order = 0;
    if (left_size != right_size) {
        magnitude_order = left_size < right_size ? -1 : 1;
    } else {
        for (std::size_t i = left_size; i > 0; --i) {
            const auto left = digits_.empty() ? digit_type{0} : digits_[i - 1U];
            const auto right = other.digits_.empty() ? digit_type{0} : other.digits_[i - 1U];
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

BcdUnpacked operator+(const BcdUnpacked& a, const BcdUnpacked& b) { return unwrap(a.try_add(b)); }

BcdUnpacked operator-(const BcdUnpacked& a, const BcdUnpacked& b) { return unwrap(a.try_sub(b)); }

BcdUnpacked operator*(const BcdUnpacked& a, const BcdUnpacked& b) { return unwrap(a.try_mul(b)); }

BcdUnpacked operator/(const BcdUnpacked& a, const BcdUnpacked& b) {
    return unwrap(BcdUnpacked::try_divmod(a, b)).quotient;
}

BcdUnpacked operator%(const BcdUnpacked& a, const BcdUnpacked& b) {
    return unwrap(BcdUnpacked::try_divmod(a, b)).remainder;
}

}  // namespace ctrlwork::bcd::unpacked
