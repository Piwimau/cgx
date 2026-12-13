#ifndef CGX_MEDIUM_STACK_HPP
#define CGX_MEDIUM_STACK_HPP

#include <algorithm>
#include <array>
#include <cassert>
#include <optional>
#include "cgx/types.hpp"

namespace cgx {

/** @brief A stack for tracking nested media. */
class MediumStack final {
private:

    /** @brief The maximum nesting depth. */
    static constexpr isize MAX_DEPTH = 8;

    /** @brief The stack of nested media. */
    std::array<isize, MAX_DEPTH> _media = { };

    /** @brief The nesting depth. */
    isize _size = 0;

public:

    /**
     * @brief Returns the index of the topmost medium of this stack.
     *
     * @return The index of the topmost medium of this stack, or `std::nullopt`
     * if this stack contains no media.
     */
    constexpr std::optional<isize> top() const noexcept {
        if (_size == 0) {
            return std::nullopt;
        }
        return _media[_size - 1];
    }

    /**
     * @brief Returns the index of the topmost medium of this stack after
     * popping a medium with a specified index, without modifying this stack.
     *
     * @param[in] index The index of the medium that would be popped.
     * @return The index of the topmost medium after popping, or `std::nullopt`
     * if no media would remain.
     */
    constexpr std::optional<isize> top_without(isize index) const noexcept {
        if ((_size == 0) || (_media[_size - 1] != index)) {
            return top();
        }
        if (_size == 1) {
            return std::nullopt;
        }
        return _media[_size - 2];
    }

    /**
     * @brief Pushes a medium with a specified index onto this stack.
     *
     * @param[in] index The index of the medium.
     *
     * @warning The behavior is undefined if the nesting depth exceeds
     * `MAX_DEPTH`.
     */
    constexpr void push(isize index) noexcept {
        assert(_size < MAX_DEPTH);
        _media[_size++] = index;
    }

    /**
     * @brief Pops a medium with a specified index off this stack.
     *
     * @param[in] index The index of the medium.
     */
    constexpr void pop(isize index) noexcept {
        auto found = std::ranges::find_last(
            _media.begin(),
            _media.begin() + _size,
            index
        );
        if (!found.empty()) {
            std::ranges::shift_left(found, 1);
            _size--;
        }
    }

};

}

#endif
