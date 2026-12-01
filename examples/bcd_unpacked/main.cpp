#include "ctrlwork/bcd_unpacked/bcd_unpacked.hpp"

#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {

int failures = 0;

void expect(bool condition, std::string_view message) {
    std::cout << (condition ? "[ OK ] " : "[ERROR] ") << message << '\n';
    if (!condition) {
        ++failures;
    }
}

} // namespace

int main() {
    using ctrlwork::AsmStatus;
    using ctrlwork::bcd::unpacked::BcdUnpacked;

    const BcdUnpacked a("12345");
    const BcdUnpacked b("6789");
    expect((a + b).to_string() == "19134", "Addition of unpacked numbers");
    expect((a - b).to_string() == "5556", "Subtraction of unpacked numbers");
    expect((a * b).to_string() == "83810205", "Multiplication of unpacked numbers");
    expect(
        (BcdUnpacked("-12345") / BcdUnpacked("67")).to_string() == "-184",
        "Division with truncation towards zero"
        );
    expect((
        BcdUnpacked("-12345") % BcdUnpacked("67")).to_string() == "-17",
        "The remainder retains the sign of the dividend."
        );

    const BcdUnpacked three_digits("123");
    const auto digits = three_digits.digits();
    expect(
        digits.size() == 3 && digits[0] == 3 && digits[1] == 2 && digits[2] == 1,
        "Each digit occupies a separate byte"
        );
    const auto invalid = BcdUnpacked::from_decimal("--10");
    expect(
        !invalid && invalid.error() == AsmStatus::ERR_INVALID_FORMAT,
        "An erroneous decimal notation is detected"
        );

    bool division_by_zero = false;
    try {
        (void)(a / BcdUnpacked("0"));
    } catch (const std::domain_error&) {
        division_by_zero = true;
    }
    expect(division_by_zero, "Division by zero results in a domain_error");

    std::cout << (failures == 0 ? "All checks passed\n" : "There are errors\n");
    return failures == 0 ? 0 : 1;
}
