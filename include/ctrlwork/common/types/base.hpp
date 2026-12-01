#ifndef CTRLWORK_COMMON_BASE_TYPES_HPP
#define CTRLWORK_COMMON_BASE_TYPES_HPP

#include <cstdint>
#include <string_view>

namespace ctrlwork {

/// Результат выполнения низкоуровневой процедуры.
///
/// Числовые значения являются частью ABI-контракта между C++ и FASM; менять их
/// без согласованного изменения ассемблерных модулей нельзя.
enum class AsmStatus : std::int32_t {
    SUCCESS = 0,                 ///< Операция завершена успешно.
    ERR_DIMENSION_MISMATCH = 1,  ///< Размеры входных данных несовместимы.
    ERR_NULL_POINTER = 2,        ///< Обнаружен недопустимый нулевой указатель.
    ERR_DIV_BY_ZERO = 3,         ///< Делитель равен нулю.
    ERR_OVERFLOW = 4,            ///< Результат не помещается в целевой тип или выделенный буфер.
    ERR_ALIASING = 5,            ///< Входной и выходной буферы перекрываются.
    ERR_INVALID_FORMAT = 6,      ///< Входные данные не соответствуют ожидаемому формату.
    ERR_BUFFER_TOO_SMALL = 7,    ///< Ёмкость выходного буфера недостаточна.
    ERR_INVALID_ARGUMENT = 8     ///< Значение аргумента не поддерживается процедурой.
};

/// Возвращает стабильное текстовое имя кода ошибки.
///
/// \param status Код, полученный от низкоуровневой процедуры.
/// \return Краткое имя кода; для неизвестного значения возвращается `unknown status`.
[[nodiscard]] constexpr std::string_view to_string(AsmStatus status) noexcept {
    switch (status) {  // перебираем все коды
        case AsmStatus::SUCCESS:
            return "success";  // 0
        case AsmStatus::ERR_DIMENSION_MISMATCH:
            return "dimension mismatch";  // 1
        case AsmStatus::ERR_NULL_POINTER:
            return "null pointer";  // 2
        case AsmStatus::ERR_DIV_BY_ZERO:
            return "division by zero";  // 3
        case AsmStatus::ERR_OVERFLOW:
            return "overflow";  // 4
        case AsmStatus::ERR_ALIASING:
            return "overlapping buffers";  // 5
        case AsmStatus::ERR_INVALID_FORMAT:
            return "invalid format";  // 6
    }
    return "unknown status";  // значение вне перечисления
}

}  // namespace ctrlwork

#endif  // CTRLWORK_COMMON_BASE_TYPES_HPP