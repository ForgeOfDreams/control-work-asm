#include "ctrlwork/text/text.hpp"

#include <iostream>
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
    using ctrlwork::text::Alignment;
    using ctrlwork::text::TextProcessor;

    constexpr std::string_view source = "Example string";
    const auto encrypted = TextProcessor::encrypt(source, "key");
    expect(static_cast<bool>(encrypted), "Data encryption returns a result");
    if (encrypted) {
        const auto decrypted = TextProcessor::decrypt(*encrypted, "key");
        expect(decrypted && *decrypted == source, "Decryption restores the original bytes");
    }

    const auto compact = TextProcessor::collapse_spaces("  a   b \t\tc  \n  next \t ");
    expect(compact && *compact == "a b c\nnext", "Excessive spaces in the lines are removed");

    const auto left = TextProcessor::align_line("abc", 7, Alignment::left);
    const auto right = TextProcessor::align_line("abc", 7, Alignment::right);
    const auto center = TextProcessor::align_line("abc", 8, Alignment::center);
    expect(left && *left == "abc    ", "Align left");
    expect(right && *right == "    abc", "Right alignment");
    expect(center && *center == "  abc   ", "Center alignment");
    const auto too_narrow = TextProcessor::align_line("long", 2, Alignment::left);
    expect(
        !too_narrow && too_narrow.error() == AsmStatus::ERR_DIMENSION_MISMATCH,
        "An overly narrow line is detected"
        );

    const auto stats = TextProcessor::statistics(
        "Hello world! Is this OK??\n\nSecond paragraph has 4 words."
        );
    expect(
        stats && stats->words == 10 && stats->sentences == 3 && stats->paragraphs == 2,
           "Counting words, sentences, and paragraphs"
           );

    std::cout << (failures == 0 ? "All checks passed\n" : "There are errors\n");
    return failures == 0 ? 0 : 1;
}
