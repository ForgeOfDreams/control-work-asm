#ifndef CTRLWORK_COMMON_MATRIX_TYPES_HPP
#define CTRLWORK_COMMON_MATRIX_TYPES_HPP

#include <cstddef>
#include <cstdint>
#include <type_traits>

#include "ctrlwork/common/types/base.hpp"

namespace ctrlwork {

/// ABI-дескриптор плотной матрицы `int32_t` в построчном порядке.
///
/// Дескриптор не владеет памятью. Размеры и порядок полей должны совпадать с
/// константами `MV_*` в `matrix_math.asm`.
struct MatrixView {
    std::int32_t* data;  ///< Указатель на первый элемент матрицы.
    std::uint64_t rows;  ///< Число строк.
    std::uint64_t cols;  ///< Число столбцов.
};

static_assert(std::is_standard_layout_v<MatrixView>);
static_assert(sizeof(MatrixView) == 24);
static_assert(offsetof(MatrixView, data) == 0);
static_assert(offsetof(MatrixView, rows) == 8);
static_assert(offsetof(MatrixView, cols) == 16);

/// Низкоуровневые матричные процедуры с C ABI.
///
/// Процедуры не выделяют память и не выбрасывают исключения. Все указатели
/// должны ссылаться на валидные дескрипторы и буферы требуемого размера.
extern "C" {

/// Вычисляет поэлементную сумму `result = a + b`.
/// Размеры всех трёх матриц должны совпадать.
[[nodiscard]] AsmStatus asm_matrix_add(const MatrixView* a, const MatrixView* b,
                                       MatrixView* result) noexcept;

/// Вычисляет поэлементную разность `result = a - b`.
/// Размеры всех трёх матриц должны совпадать.
[[nodiscard]] AsmStatus asm_matrix_sub(const MatrixView* a, const MatrixView* b,
                                       MatrixView* result) noexcept;

/// Вычисляет матричное произведение `result = a * b`.
/// Число столбцов `a` должно совпадать с числом строк `b`; буферы результата
/// и обоих операндов не должны перекрываться.
[[nodiscard]] AsmStatus asm_matrix_mul(const MatrixView* a, const MatrixView* b,
                                       MatrixView* result) noexcept;

/// Вычисляет транспонированную матрицу `result = a^T`.
/// Буферы входной и выходной матриц не должны перекрываться.
[[nodiscard]] AsmStatus asm_matrix_transpose(const MatrixView* a, MatrixView* result) noexcept;

}  // extern "C"

}  // namespace ctrlwork

#endif  // CTRLWORK_COMMON_MATRIX_TYPES_HPP
