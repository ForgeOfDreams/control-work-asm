#ifndef CTRLWORK_MATRIX_MATRIX_HPP
#define CTRLWORK_MATRIX_MATRIX_HPP

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <initializer_list>
#include <iosfwd>
#include <span>
#include <string_view>
#include <vector>

#include "ctrlwork/common/types/matrix.hpp"
#include "ctrlwork/matrix/export.h"

namespace ctrlwork::matrix {

#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4251)
#endif

/// Плотная матрица элементов `int32_t` с построчным хранением.
///
/// Инвариант класса: число элементов равно `rows() * cols()`. Класс владеет
/// памятью; низкоуровневые арифметические циклы выполняются процедурами FASM.
class CTRLWORK_MATRIX_EXPORT Matrix {
   public:
    using value_type = std::int32_t;
    using size_type = std::uint64_t;

    /// Создаёт пустую матрицу `0 × 0`.
    Matrix() noexcept = default;

    /// Создаёт матрицу заданного размера, заполненную нулями.
    ///
    /// \throws std::length_error Если число элементов не представимо типом `size_t`.
    Matrix(size_type rows, size_type cols);

    /// Создаёт матрицу из элементов, перечисленных построчно.
    ///
    /// \throws std::invalid_argument Если число элементов не совпадает с `rows * cols`.
    /// \throws std::length_error Если размер матрицы недопустим.
    Matrix(size_type rows, size_type cols, std::initializer_list<value_type> init);

    Matrix(const Matrix&) = default;
    Matrix& operator=(const Matrix&) = default;

    /// Перемещает матрицу; источник становится пустой матрицей `0 × 0`.
    Matrix(Matrix&& other) noexcept;

    /// Перемещает содержимое; источник становится пустой матрицей `0 × 0`.
    Matrix& operator=(Matrix&& other) noexcept;
    ~Matrix() = default;

    /// Возвращает число строк.
    [[nodiscard]] size_type rows() const noexcept { return rows_; }

    /// Возвращает число столбцов.
    [[nodiscard]] size_type cols() const noexcept { return cols_; }

    /// Возвращает число элементов.
    [[nodiscard]] size_type size() const noexcept { return data_.size(); }

    /// Проверяет, содержит ли матрица элементы.
    [[nodiscard]] bool empty() const noexcept { return data_.empty(); }

    /// Возвращает ссылку на элемент без проверок границ в режиме Release.
    ///
    /// В отладочной сборке условие проверяется с помощью `assert`.
    /// \pre `row < rows()` и `col < cols()`.
    [[nodiscard]] value_type& operator()(size_type row, size_type col) noexcept {
        assert(row < rows_ && col < cols_ && "Индекс матрицы вне диапазона");
        return data_[row * cols_ + col];
    }

    /// Возвращает константную ссылку на элемент без проверок границ в режиме Release.
    ///
    /// \pre `row < rows()` и `col < cols()`.
    [[nodiscard]] const value_type& operator()(size_type row, size_type col) const noexcept {
        assert(row < rows_ && col < cols_ && "Индекс матрицы вне диапазона");
        return data_[row * cols_ + col];
    }

    /// Возвращает элемент с проверкой границ.
    /// \throws std::out_of_range Если индекс выходит за пределы матрицы.
    [[nodiscard]] value_type& at(size_type row, size_type col);

    /// Возвращает константную ссылку на элемент с проверкой границ.
    /// \throws std::out_of_range Если индекс выходит за пределы матрицы.
    [[nodiscard]] const value_type& at(size_type row, size_type col) const;

    /// Предоставляет изменяемый непрерывный диапазон элементов в построчном порядке.
    [[nodiscard]] std::span<value_type> elements() noexcept { return data_; }

    /// Предоставляет неизменяемый непрерывный диапазон элементов в построчном порядке.
    [[nodiscard]] std::span<const value_type> elements() const noexcept { return data_; }

    /// Создаёт ABI-дескриптор для низкоуровневой операции чтения/записи.
    [[nodiscard]] MatrixView view() noexcept;

    /// Создаёт ABI-дескриптор для передачи матрицы на чтение.
    [[nodiscard]] MatrixView view() const noexcept;

    /// Заполняет матрицу последовательными значениями с беззнаковым циклическим переносом.
    void fill_sequence(value_type start_value = 1) noexcept;

    /// Печатает заголовок и содержимое матрицы в стандартный поток вывода.
    void print(std::string_view title) const;

    /// Печатает заголовок и содержимое матрицы в указанный поток.
    void print(std::string_view title, std::ostream& os) const;

    /// Складывает матрицы одинакового размера.
    /// \throws std::invalid_argument Если размеры операндов различаются.
    /// \throws std::runtime_error Если элемент результата не помещается в `int32_t`.
    [[nodiscard]] Matrix operator+(const Matrix& other) const;

    /// Вычитает матрицы одинакового размера.
    /// \throws std::invalid_argument Если размеры операндов различаются.
    /// \throws std::runtime_error Если элемент результата не помещается в `int32_t`.
    [[nodiscard]] Matrix operator-(const Matrix& other) const;

    /// Вычисляет матричное произведение.
    /// \throws std::invalid_argument Если число столбцов левого операнда не равно
    /// числу строк правого операнда.
    /// \throws std::runtime_error Если элемент результата не помещается в `int32_t`.
    [[nodiscard]] Matrix operator*(const Matrix& other) const;

    /// Возвращает транспонированную копию матрицы.
    [[nodiscard]] Matrix transposed() const;

    /// Сравнивает размеры и все элементы двух матриц.
    [[nodiscard]] bool operator==(const Matrix&) const = default;

    /// Вычисляет сумму без исключений; ошибку возвращает в `std::expected`.
    /// Возвращает `ERR_OVERFLOW`, если элемент результата не помещается в `int32_t`.
    [[nodiscard]] static std::expected<Matrix, AsmStatus> add(const Matrix& a, const Matrix& b);

    /// Вычисляет разность без исключений; ошибку возвращает в `std::expected`.
    /// Возвращает `ERR_OVERFLOW`, если элемент результата не помещается в `int32_t`.
    [[nodiscard]] static std::expected<Matrix, AsmStatus> sub(const Matrix& a, const Matrix& b);

    /// Вычисляет произведение без исключений; ошибку возвращает в `std::expected`.
    /// Возвращает `ERR_OVERFLOW`, если элемент результата не помещается в `int32_t`.
    [[nodiscard]] static std::expected<Matrix, AsmStatus> mul(const Matrix& a, const Matrix& b);

    /// Вычисляет транспонированную матрицу без исключений.
    [[nodiscard]] static std::expected<Matrix, AsmStatus> transpose(const Matrix& a);

   private:
    /// Проверяет произведение размеров и возвращает число элементов.
    /// \throws std::length_error Если результат переполняет `size_t`.
    [[nodiscard]] static std::size_t checked_size(size_type rows, size_type cols);

    /// Проверяет индексы элемента.
    /// \throws std::out_of_range Если индекс выходит за границы.
    void check_bounds(size_type row, size_type col) const;

    size_type rows_{0};
    size_type cols_{0};
    std::vector<value_type> data_;
};

#ifdef _MSC_VER
#pragma warning(pop)
#endif

}  // namespace ctrlwork::matrix

#endif  // CTRLWORK_MATRIX_MATRIX_HPP
