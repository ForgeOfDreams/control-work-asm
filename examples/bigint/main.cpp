#include "ctrlwork/bigint/bigint.hpp"

#include <format>
#include <iostream>
#include <stdexcept>

namespace {

int failures = 0;

void expect(bool ok, const char* what) {
    std::cout << (ok ? "[ OK ] " : "[ ERROR ] ") << what << std::endl;
    if (!ok) {
        ++failures;
    }
}

}  // namespace


int main() {
    using ctrlwork::AsmStatus;
    using ctrlwork::bigint::BigInt;

    BigInt factorial = 1;
    for (int i = 2; i <= 30; ++i) {
        factorial *= i;
    }
    expect(factorial.to_string() == "265252859812191058636308480000000", "30! - multiplication and decimal output");

    BigInt power = 1;
    for (int i = 0; i < 128; ++i) {
        power += power;
    }
    expect(power.to_string() == "340282366920938463463374607431768211456", "2^128 - addition with carry between digit positions");
    expect(power.limb_count() == 3, "2^128 occupies three machine words");

    const BigInt ten19("10000000000000000000");
    const auto parts = BigInt::divmod(power, ten19);
    expect(
        parts && parts->quotient.to_string() == "34028236692093846346" &&
        parts->remainder.to_string() == "3374607431768211456",
        "division of 2^128 by 10^19 with remainder"
        );

    const BigInt a("123456789012345678901234567890");
    expect((a * a).to_string() == "15241578753238836750495351562536198787501905199875019052100", "square of a large integer");
    expect(a / 97 == BigInt("1272750402189130710322005854") && a % 97 == 52, "quotient and remainder when dividing by 97");
    expect((a / 97) * 97 + a % 97 == a, "verification of the division identity q * b + r = a");

    expect(BigInt(-7) / 2 == -3 && BigInt(-7) % 2 == -1, "The quotient of a negative number is truncated toward zero.");
    expect(BigInt(5) - 8 == -3 && -BigInt(0) == 0, "subtraction and normalization of the zero sign");
    expect(BigInt(-5) < BigInt(3) && power > a, "comparison of large integers");

    const BigInt power256 = power * power;
    expect(power256 / power == power && (power256 % power).is_zero(), "checking division of 2^256 by 2^128");

    bool threw = false;
    try {
        (void)(a / BigInt(0));
    } catch (const std::domain_error&) {
        threw = true;
    }
    expect(threw, "division by zero causes a domain_error");

    const auto bad = BigInt::from_decimal("12x4");
    expect(!bad && bad.error() == AsmStatus::ERR_INVALID_FORMAT, "an erroneous decimal string is rejected");

    std::cout << (failures == 0 ? "All checks passed" : "Validation errors found") << std::endl;
    return failures == 0 ? 0 : 1;
}
