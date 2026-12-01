#include <array>
#include <limits>
#include <string>
#include <vector>

#include "ctrlwork/text/text.hpp"

namespace ctrlwork::text {

static_assert(
    sizeof(std::size_t) == sizeof(std::uint64_t),
    "The public text-processing ABI is designed for 64-bit sizes."
    );

/// Преобразует шестнадцатеричный символ в значение `0..15`.
[[nodiscard]] constexpr int hex_value(char ch) noexcept {
    if (ch >= '0' && ch <= '9') {
        return ch - '0';
    }
    if (ch >= 'a' && ch <= 'f') {
        return ch - 'a' + 10;
    }
    if (ch >= 'A' && ch <= 'F') {
        return ch - 'A' + 10;
    }
    return -1;
}

std::expected<std::string, AsmStatus> TextProcessor::transform_bytes(
    std::string_view input,
    std::string_view key
    ) {
    if (key.empty()) {
        return std::unexpected(AsmStatus::ERR_INVALID_ARGUMENT);
    }

    std::string output(input);
    MutableTextBuffer buffer{
        output.data(),
        static_cast<std::uint64_t>(output.size()),
        static_cast<std::uint64_t>(output.size())
    };
    const TextView key_view{key.data(), static_cast<std::uint64_t>(key.size())};
    const AsmStatus status = asm_text_xor(&buffer, &key_view);
    if (status != AsmStatus::SUCCESS) {
        return std::unexpected(status);
    }
    return output;
}

std::expected<std::string, AsmStatus> TextProcessor::encrypt(
    std::string_view plaintext,
    std::string_view key
    ) {
    auto transformed = transform_bytes(plaintext, key);
    if (!transformed) {
        return std::unexpected(transformed.error());
    }

    constexpr std::string_view digits{"0123456789abcdef"};
    std::string encoded;
    if (transformed->size() > encoded.max_size() / 2U) {
        return std::unexpected(AsmStatus::ERR_OVERFLOW);
    }
    encoded.resize(transformed->size() * 2U);
    for (std::size_t i = 0; i < transformed->size(); ++i) {
        const auto value = static_cast<unsigned char>((*transformed)[i]);
        encoded[2U * i] = digits[value >> 4U];
        encoded[2U * i + 1U] = digits[value & 0x0FU];
    }
    return encoded;
}

std::expected<std::string, AsmStatus> TextProcessor::decrypt(
    std::string_view ciphertext_hex,
    std::string_view key
    ) {
    if (key.empty()) {
        return std::unexpected(AsmStatus::ERR_INVALID_ARGUMENT);
    }
    if ((ciphertext_hex.size() & 1U) != 0U) {
        return std::unexpected(AsmStatus::ERR_INVALID_FORMAT);
    }

    std::string binary(ciphertext_hex.size() / 2U, '\0');
    for (std::size_t i = 0; i < binary.size(); ++i) {
        const int high = hex_value(ciphertext_hex[2U * i]);
        const int low = hex_value(ciphertext_hex[2U * i + 1U]);
        if (high < 0 || low < 0) {
            return std::unexpected(AsmStatus::ERR_INVALID_FORMAT);
        }
        binary[i] = static_cast<char>((high << 4) | low);
    }
    return transform_bytes(binary, key);
}

std::expected<std::string, AsmStatus> TextProcessor::collapse_spaces(std::string_view input) {
    std::string output(input.size(), '\0');
    const TextView input_view{input.data(), static_cast<std::uint64_t>(input.size())};
    MutableTextBuffer output_view{output.data(), static_cast<std::uint64_t>(output.size()), 0};
    const AsmStatus status = asm_text_collapse_spaces(&input_view, &output_view);
    if (status != AsmStatus::SUCCESS) {
        return std::unexpected(status);
    }
    output.resize(static_cast<std::size_t>(output_view.length));
    return output;
}

std::expected<std::string, AsmStatus> TextProcessor::align_line(
    std::string_view input,
    std::size_t width,
    Alignment alignment
    ) {
    if (input.find('\n') != std::string_view::npos || input.find('\r') != std::string_view::npos) {
        return std::unexpected(AsmStatus::ERR_INVALID_ARGUMENT);
    }

    std::string output;
    if (width > output.max_size()) {
        return std::unexpected(AsmStatus::ERR_BUFFER_TOO_SMALL);
    }
    output.resize(width);

    const TextView input_view{input.data(), static_cast<std::uint64_t>(input.size())};
    MutableTextBuffer output_view{output.data(), static_cast<std::uint64_t>(output.size()), 0};
    const AsmStatus status = asm_text_align_line(
        &input_view, &output_view,
        static_cast<std::uint64_t>(width),
        static_cast<std::uint32_t>(alignment)
        );
    if (status != AsmStatus::SUCCESS) {
        return std::unexpected(status);
    }
    output.resize(static_cast<std::size_t>(output_view.length));
    return output;
}

std::expected<Statistics, AsmStatus> TextProcessor::statistics(std::string_view input) {
    const TextView input_view{input.data(), static_cast<std::uint64_t>(input.size())};
    TextStatisticsView result{};
    const AsmStatus status = asm_text_statistics(&input_view, &result);
    if (status != AsmStatus::SUCCESS) {
        return std::unexpected(status);
    }
    return Statistics{result.words, result.sentences, result.paragraphs};
}

}  // namespace ctrlwork::text
