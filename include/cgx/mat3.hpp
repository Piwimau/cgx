#ifndef CGX_MAT3_HPP
#define CGX_MAT3_HPP

#include <algorithm>
#include <array>
#include <cassert>
#include <span>
#include "cgx/types.hpp"
#include "cgx/vec3.hpp"

namespace cgx {

/** @brief A 3x3 matrix. */
class Mat3 final {
public:

    /** @brief The number of rows. */
    static constexpr isize ROWS = 3;

    /** @brief The number of columns. */
    static constexpr isize COLS = 3;

private:

    /** @brief The elements. */
    std::array<f32, ROWS * COLS> _elems;

public:

    /** @brief Constructs a matrix with all elements set to zero. */
    constexpr Mat3() noexcept : _elems({ }) { }

    /**
     * @brief Constructs a matrix with the specified elements.
     *
     * @param[in] e00 The element at row `0` and column `0`.
     * @param[in] e01 The element at row `0` and column `1`.
     * @param[in] e02 The element at row `0` and column `2`.
     * @param[in] e10 The element at row `1` and column `0`.
     * @param[in] e11 The element at row `1` and column `1`.
     * @param[in] e12 The element at row `1` and column `2`.
     * @param[in] e20 The element at row `2` and column `0`.
     * @param[in] e21 The element at row `2` and column `1`.
     * @param[in] e22 The element at row `2` and column `2`.
     *
     * @note The elements must be specified in row-major order.
     */
    constexpr Mat3(
        f32 e00,
        f32 e01,
        f32 e02,
        f32 e10,
        f32 e11,
        f32 e12,
        f32 e20,
        f32 e21,
        f32 e22
    ) noexcept
        : _elems({ e00, e01, e02, e10, e11, e12, e20, e21, e22 }) { }

    /**
     * @brief Constructs a matrix with the specified elements.
     *
     * @param[in] elems The elements of the matrix.
     *
     * @note The elements must be specified in row-major order.
     */
    constexpr Mat3(std::span<const f32, ROWS * COLS> elems) noexcept {
        std::ranges::copy(elems, _elems.begin());
    }

    /**
     * @brief Constructs an identity matrix.
     *
     * @return An identity matrix.
     */
    static constexpr Mat3 identity() noexcept {
        return {
            1.0F, 0.0F, 0.0F,
            0.0F, 1.0F, 0.0F,
            0.0F, 0.0F, 1.0F
        };
    }

    /**
     * @brief Returns a row of this matrix.
     *
     * @param[in] row The index of the row.
     * @return The row of this matrix.
     */
    constexpr std::span<const f32, COLS> operator[](isize row) const noexcept {
        assert((row >= 0) && (row < ROWS));
        return std::span<const f32, COLS>(_elems.data() + row * COLS, COLS);
    }

    /**
     * @brief Returns a row of this matrix.
     *
     * @param[in] row The index of the row.
     * @return The row of this matrix.
     */
    constexpr std::span<f32, COLS> operator[](isize row) noexcept {
        assert((row >= 0) && (row < ROWS));
        return std::span<f32, COLS>(_elems.data() + row * COLS, COLS);
    }

    /**
     * @brief Multiplies this matrix by a scalar.
     *
     * @param[in] rhs The scalar to multiply by.
     * @return A reference to this matrix.
     */
    constexpr Mat3& operator*=(f32 rhs) noexcept {
        for (isize i = 0; i < ROWS; i++) {
            for (isize j = 0; j < COLS; j++) {
                (*this)[i][j] *= rhs;
            }
        }
        return *this;
    }

    /**
     * @brief Multiplies a matrix by a scalar.
     *
     * @param[in] lhs The matrix to multiply.
     * @param[in] rhs The scalar to multiply by.
     * @return The product of the matrix and the scalar.
     */
    friend constexpr Mat3 operator*(Mat3 lhs, f32 rhs) noexcept {
        lhs *= rhs;
        return lhs;
    }

    /**
     * @brief Multiplies a matrix by a scalar.
     *
     * @param[in] lhs The scalar to multiply by.
     * @param[in] rhs The matrix to multiply.
     * @return The product of the matrix and the scalar.
     */
    friend constexpr Mat3 operator*(f32 lhs, Mat3 rhs) noexcept {
        rhs *= lhs;
        return rhs;
    }

    /**
     * @brief Multiplies a matrix by a vector.
     *
     * @param[in] lhs The matrix to multiply.
     * @param[in] rhs The vector to multiply by.
     * @return The product of the matrix and the vector.
     */
    friend constexpr Vec3 operator*(const Mat3& lhs, const Vec3& rhs) noexcept {
        return {
            .x = lhs[0][0] * rhs.x + lhs[0][1] * rhs.y + lhs[0][2] * rhs.z,
            .y = lhs[1][0] * rhs.x + lhs[1][1] * rhs.y + lhs[1][2] * rhs.z,
            .z = lhs[2][0] * rhs.x + lhs[2][1] * rhs.y + lhs[2][2] * rhs.z
        };
    }

    /**
     * @brief Multiplies this matrix by another matrix.
     *
     * @param[in] rhs The matrix to multiply by.
     * @return A reference to this matrix.
     */
    constexpr Mat3& operator*=(const Mat3& rhs) noexcept {
        Mat3 result;
        for (isize i = 0; i < ROWS; i++) {
            for (isize j = 0; j < COLS; j++) {
                for (isize k = 0; k < COLS; k++) {
                    result[i][j] += (*this)[i][k] * rhs[k][j];
                }
            }
        }
        *this = result;
        return *this;
    }

    /**
     * @brief Multiplies two matrices.
     *
     * @param[in] lhs The first matrix.
     * @param[in] rhs The second matrix.
     * @return The product of the two matrices.
     */
    friend constexpr Mat3 operator*(Mat3 lhs, const Mat3& rhs) noexcept {
        lhs *= rhs;
        return lhs;
    }

    /**
     * @brief Returns the elements of this matrix.
     *
     * @return The elements of this matrix.
     */
    constexpr std::span<const f32, ROWS * COLS> elems() const noexcept {
        return std::span<const f32, ROWS * COLS>(_elems.data(), ROWS * COLS);
    }

    /**
     * @brief Returns the elements of this matrix.
     *
     * @return The elements of this matrix.
     */
    constexpr std::span<f32, ROWS * COLS> elems() noexcept {
        return std::span<f32, ROWS * COLS>(_elems.data(), ROWS * COLS);
    }

    /**
     * @brief Returns the transpose of this matrix.
     *
     * @return The transpose of this matrix.
     */
    constexpr Mat3 transpose() const noexcept {
        Mat3 result;
        for (isize i = 0; i < ROWS; i++) {
            for (isize j = 0; j < COLS; j++) {
                result[i][j] = (*this)[j][i];
            }
        }
        return result;
    }

    /**
     * @brief Returns the determinant of this matrix.
     *
     * @return The determinant of this matrix.
     */
    constexpr f32 determinant() const noexcept {
        const Mat3& m = *this;
        return m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1])
            - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0])
            + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
    }

    /**
     * @brief Returns the inverse of this matrix.
     *
     * @return The inverse of this matrix.
     *
     * @warning The behavior is undefined if this matrix is not invertible
     * (i.e., its determinant is zero).
     */
    constexpr Mat3 inverse() const noexcept {
        f32 invDet = 1.0F / determinant();
        const Mat3& m = *this;
        return {
            invDet * (m[1][1] * m[2][2] - m[1][2] * m[2][1]),
            invDet * (m[0][2] * m[2][1] - m[0][1] * m[2][2]),
            invDet * (m[0][1] * m[1][2] - m[0][2] * m[1][1]),
            invDet * (m[1][2] * m[2][0] - m[1][0] * m[2][2]),
            invDet * (m[0][0] * m[2][2] - m[0][2] * m[2][0]),
            invDet * (m[0][2] * m[1][0] - m[0][0] * m[1][2]),
            invDet * (m[1][0] * m[2][1] - m[1][1] * m[2][0]),
            invDet * (m[0][1] * m[2][0] - m[0][0] * m[2][1]),
            invDet * (m[0][0] * m[1][1] - m[0][1] * m[1][0])
        };
    }

    /**
     * @brief Returns the trace of this matrix.
     *
     * @return The trace of this matrix.
     */
    constexpr f32 trace() const noexcept {
        return (*this)[0][0] + (*this)[1][1] + (*this)[2][2];
    }

};

}

#endif
