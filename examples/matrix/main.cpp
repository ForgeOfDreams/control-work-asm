#include <ctrlwork/matrix/matrix.hpp>

#include <iostream>
#include <stdexcept>

namespace {

int failures = 0;

void expect(bool ok, const char* what) {
    std::cout << (ok ? "[ OK ] " : "[ ERROR ] ") << what << '\n';
    if (!ok) {
        ++failures;
    }
}

template <typename Exception, typename F>
bool throws(F&& f) {
    try {
        f();
    } catch (const Exception&) {
        return true;
    }
    return false;
}

}  // namespace

int main() {
    using ctrlwork::AsmStatus;
    using ctrlwork::matrix::Matrix;

    const Matrix a(2, 3, {1, 2, 3, 4, 5, 6});
    const Matrix b(3, 2, {7, 8, 9, 10, 11, 12});

    a.print("A");
    b.print("B");

    // const Matrix sum = a + b; // ошибка из-за размера матриц
    const Matrix sum = a + a;
    sum.print("A + A");
    expect(sum == Matrix(2, 3, {2, 4, 6, 8, 10, 12}), "addition via operator+");
    expect(sum - a == a, "subtraction via an operator-");

    const Matrix product = a * b;
    expect(product == Matrix(2, 2, {58, 64, 139, 154}), "multiplication via operator*");
    expect(a.transposed() == Matrix(3, 2, {1, 4, 2, 5, 3, 6}), "transposition");

    Matrix m(2, 2);
    m(0, 1) = 5;
    expect(m.at(0, 1) == 5 && m(1, 1) == 0, "access to elements");
    expect(throws<std::out_of_range>([&] { (void)m.at(2, 0); }), "at() bounds checking");
    expect(throws<std::invalid_argument>([&] { (void)(a * a); }), "check for incompatible dimensions");

    const auto bad = Matrix::add(a, b);
    expect(!bad && bad.error() == AsmStatus::ERR_DIMENSION_MISMATCH, "size error is returned via expected");

    const Matrix empty;
    expect((empty + empty).empty(), "addition of empty matrices");

    product.print("A * B");
    std::cout << (failures == 0 ? "All checks passed" : "Validation errors found") << std::endl;

    return failures == 0 ? 0 : 1;
}
