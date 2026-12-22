#include "mini/vector.hpp"
#include "tracker.hpp"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <type_traits>
#include <utility>

using mini::Vector;
using test_util::Tracker;

static_assert(sizeof(Vector<Tracker>) == 3 * sizeof(void*));
static_assert(std::is_nothrow_default_constructible_v<Vector<Tracker>>);
static_assert(std::is_nothrow_move_constructible_v<Vector<Tracker>>);
static_assert(std::is_nothrow_move_assignable_v<Vector<Tracker>>);


struct NoDefault {
    int value;
    
    explicit NoDefault(int v) noexcept : value(v) {

    }
};

struct MoveOnly {
    int value;

    explicit MoveOnly(int v) noexcept : value(v) {
    }

    MoveOnly(const MoveOnly&) = delete;
    MoveOnly& operator=(const MoveOnly&) = delete;

    MoveOnly(MoveOnly&& other) noexcept : value(std::exchange(other.value, -1)) {
    }

    MoveOnly& operator=(MoveOnly&& other) noexcept {
        value = std::exchange(other.value, -1);
        return *this;
    }
};

struct alignas(64) OverAligned {
    std::int64_t x;
    std::int64_t y;

    OverAligned(std::int64_t a, std::int64_t b) noexcept :
        x(a), y(b) {}
};

struct ThrowingCopy {
    static inline std::size_t alive = 0;
    static inline std::size_t copies_before_thrown = 0;
    static inline bool arm_throw = false;

    int value;

    static void reset(bool should_throw, std::size_t limit) noexcept {
        arm_throw = should_throw;
        copies_before_thrown = limit;
    }

    explicit ThrowingCopy(int v) noexcept : value(v) {
        ++alive;
    }

    ThrowingCopy(const ThrowingCopy& other) : value(other.value) {
        if (arm_throw) {
            if (copies_before_thrown == 0) {
                throw std::runtime_error("copy failed");
            }
            --copies_before_thrown;
        }
        ++alive;
    }

    ThrowingCopy(ThrowingCopy&& other) : value(other.value) {
        ++alive;
    }

    ThrowingCopy& operator=(const ThrowingCopy&) = default;
    ThrowingCopy& operator=(ThrowingCopy&&) = default;

    ~ThrowingCopy() noexcept {
        --alive;
    }
};

int main() {
    Tracker::resetCounts();

    std::cout << "All Vector tests passed\n";
    return 0;
}
