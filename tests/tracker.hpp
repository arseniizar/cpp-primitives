#pragma once

#include <cstddef>

namespace test_util {

struct Tracker {
    static inline std::size_t alive = 0;
    static inline std::size_t default_ctors = 0;
    static inline std::size_t value_ctors = 0;
    static inline std::size_t copy_ctors = 0;
    static inline std::size_t move_ctors = 0;
    static inline std::size_t copy_assigns = 0;
    static inline std::size_t move_assigns = 0;
    static inline std::size_t dtors = 0;

    int value{0};

    static void resetCounts() noexcept {
        alive = 0;
        default_ctors = 0;
        value_ctors = 0;
        copy_ctors = 0;
        move_ctors = 0;
        copy_assigns = 0;
        move_assigns = 0;
        dtors = 0;
    }

    Tracker() noexcept : value(0) {
        ++alive;
        ++default_ctors;
    }

    explicit Tracker(int v) noexcept : value(v) {
        ++alive;
        ++value_ctors;
    }

    Tracker(const Tracker& other) noexcept : value(other.value) {
        ++alive;
        ++copy_ctors;
    }

    Tracker(Tracker&& other) noexcept : value(other.value) {
        other.value = -1;
        ++alive;
        ++move_ctors;
    }

    Tracker& operator=(const Tracker& other) noexcept {
        value = other.value;
        ++copy_assigns;
        return *this;
    }

    Tracker& operator=(Tracker&& other) noexcept {
        value = other.value;
        other.value = -1;
        ++move_assigns;
        return *this;
    }

    ~Tracker() noexcept {
        --alive;
        ++dtors;
    }
};

}
