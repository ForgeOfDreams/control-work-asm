#include "ctrlwork/bcd_packed/bcd_packed.hpp"

#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {

int failures = 0;

void expect(bool condition, std::string_view message) {
    std::cout << (condition ? "[ ОК ] " : "[ОШИБКА] ") << message << '\n';
    if (!condition) {
        ++failures;
    }
}

} // namespace

int main() {
    using ctrlwork::AsmStatus;
    using ctrlwork::bcd::packed::BcdPacked;

    const BcdPacked a("12345");
    const BcdPacked b("6789");
    expect((a + b).to_string() == "19134", "Addition of packed numbers");
    expect((a - b).to_string() == "5556", "Subtraction of packed numbers");
    expect((a * b).to_string() == "83810205", "Multiplication of packed numbers");
    expect((BcdPacked("-12345") / BcdPacked("67")).to_string() == "-184",
           "Деление с усечением к нулю");
    expect((BcdPacked("-12345") % BcdPacked("67")).to_string() == "-17",
           "Остаток сохраняет знак делимого");

    const BcdPacked three_digits("123");
    const auto packed = three_digits.packed_bytes();
    expect(
        packed.size() == 2 && packed[0] == 0x23 && packed[1] == 0x01,
        "Two digits are stored in a single byte"
        );
    const auto invalid = BcdPacked::from_decimal("12x3");
    expect(
        !invalid && invalid.error() == AsmStatus::ERR_INVALID_FORMAT,
        "An erroneous decimal notation is detected"
        );

    bool division_by_zero = false;
    try {
        (void)(a / BcdPacked("0"));
    } catch (const std::domain_error&) {
        division_by_zero = true;
    }
    expect(division_by_zero, "Division by zero results in a domain_error");

    std::cout << (failures == 0 ? "All checks passed\n" : "There are errors\n");
    return failures == 0 ? 0 : 1;
}
