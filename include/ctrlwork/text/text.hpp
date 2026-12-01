#ifndef CTRLWORK_TEXT_TEXT_HPP
#define CTRLWORK_TEXT_TEXT_HPP

#include "ctrlwork/common/types/text.hpp"
#include "ctrlwork/text/export.h"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

namespace ctrlwork::text {

/// Способ выравнивания одной строки в поле заданной ширины.
enum class Alignment : std::uint32_t {
    left = 0,
    right = 1,
    center = 2
};

/// Статистика текста по правилам, определённым в документации модуля.
struct Statistics {
    std::uint64_t words{0};
    std::uint64_t sentences{0};
    std::uint64_t paragraphs{0};

    bool operator==(const Statistics&) const = default;
};

/// Процедуры обработки текста; основные циклы выполняются ассемблерным ядром.
/// Обработка ориентирована на байты и ASCII-разделители, а не на графемы Unicode.
class CTRLWORK_TEXT_EXPORT TextProcessor {
public:
    /// Применяет повторяющийся XOR-ключ к байтам строки; операция симметрична.
    /// @note XOR с повторяющимся ключом предназначен для учебной демонстрации и не является криптостойким шифрованием.
    [[nodiscard]] static std::expected<std::string, AsmStatus> transform_bytes(
        std::string_view input,
        std::string_view key
        );

    /// Преобразует байты повторяющимся XOR-ключом и возвращает шестнадцатеричную запись.
    /// @note Метод не предназначен для защиты конфиденциальных данных.
    [[nodiscard]] static std::expected<std::string, AsmStatus> encrypt(
        std::string_view plaintext,
        std::string_view key
        );

    /// Восстанавливает байты из шестнадцатеричной записи, созданной функцией `encrypt`.
    /// Для пустого ключа возвращает `ERR_INVALID_ARGUMENT`, для неверного HEX — `ERR_INVALID_FORMAT`.
    [[nodiscard]] static std::expected<std::string, AsmStatus> decrypt(
        std::string_view ciphertext_hex, std::string_view key);

    /// Схлопывает серии пробелов и табуляций, удаляет горизонтальные пробелы по краям строк.
    [[nodiscard]] static std::expected<std::string, AsmStatus> collapse_spaces(
        std::string_view input
        );

    /// Выравнивает одну строку по левому краю, правому краю или центру.
    /// Если ширина меньше длины строки, возвращает `ERR_DIMENSION_MISMATCH`.
    [[nodiscard]] static std::expected<std::string, AsmStatus> align_line(
        std::string_view input,
        std::size_t width,
        Alignment alignment
        );

    /// Подсчитывает слова, предложения и непустые абзацы по ASCII-разделителям и пунктуации.
    [[nodiscard]] static std::expected<Statistics, AsmStatus> statistics(
        std::string_view input
        );
};

} // namespace ctrlwork::text

#endif // CTRLWORK_TEXT_TEXT_HPP
