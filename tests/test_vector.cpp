#include "mini/vector.hpp"
#include "tracker.hpp"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <new>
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

    {
        Vector<Tracker> v;
        assert(v.empty());
        assert(v.size() == 0);
        assert(v.capacity() == 0);
        assert(v.data() == nullptr);
        assert(v.begin() == v.end());
        assert(Tracker::alive == 0);
    }

    {
        Tracker::resetCounts();
        Vector<Tracker> v;
        v.reserve(16);
        assert(v.empty());
        assert(v.size() == 0);
        assert(v.capacity() == 16);
        assert(v.data() != nullptr);
        assert(Tracker::alive == 0);
        assert(Tracker::default_ctors == 0);

        v.reserve(4);
        assert(v.capacity() == 16);

        bool overflow_threw = false;
        try {
            v.reserve(std::numeric_limits<std::size_t>::max());
        } catch (const std::bad_alloc&) {
            overflow_threw = true;
        }
        assert(overflow_threw);
        assert(v.capacity() == 16);
    }
    assert(Tracker::alive == 0);

    {
        Tracker::resetCounts();
        Vector<Tracker> v;
        v.reserve(4);

        v.emplace_back(10);
        v.emplace_back(20);
        assert(v.size() == 2);
        assert(Tracker::alive == 2);
        assert(Tracker::value_ctors == 2);
        assert(Tracker::copy_ctors == 0);
        assert(Tracker::move_ctors == 0);

        Tracker lval(30);
        v.push_back(lval);
        v.push_back(Tracker(40));
        assert(v.size() == 4);
        assert(v.capacity() == 4);
        assert(v[0].value == 10);
        assert(v[1].value == 20);
        assert(v[2].value == 30);
        assert(v[3].value == 40);

        std::size_t copies_before_grow = Tracker::copy_ctors;
        v.emplace_back(50);
        assert(v.size() == 5);
        assert(v.capacity() == 8);
        assert(v[4].value == 50);
        assert(Tracker::copy_ctors == copies_before_grow);
        assert(Tracker::move_ctors >= 4);
    }
    assert(Tracker::alive == 0);

    {
        Vector<Tracker> v;
        for (int i = 0; i < 5; ++i) {
            v.emplace_back(i * 10);
        }

        const Vector<Tracker>& cref = v;
        assert(cref.front().value == 0);
        assert(cref.back().value == 40);
        assert(cref[2].value == 20);
        assert(cref.at(3).value == 30);

        v.front().value = 1;
        v.back().value = 41;
        assert(v[0].value == 1);
        assert(v[4].value == 41);

        int sum = 0;
        for (const Tracker& item : cref) {
            sum += item.value;
        }
        assert(sum == 1 + 10 + 20 + 30 + 41);

        bool threw = false;
        try {
            (void)cref.at(5);
        } catch (const std::out_of_range&) {
            threw = true;
        }
        assert(threw);

        v.pop_back();
        assert(v.size() == 4);
        assert(v.back().value == 30);
        assert(Tracker::alive == 4);

        std::size_t cap_before_clear = v.capacity();
        v.clear();
        assert(v.empty());
        assert(v.size() == 0);
        assert(v.capacity() == cap_before_clear);
        assert(Tracker::alive == 0);
    }
    assert(Tracker::alive == 0);

    {
        Vector<Tracker> a;
        a.emplace_back(1);
        a.emplace_back(2);
        a.emplace_back(3);

        Vector<Tracker> b(a);
        assert(b.size() == 3);
        assert(b[0].value == 1);
        assert(b[2].value == 3);
        assert(b.data() != a.data());
        assert(Tracker::alive == 6);

        Vector<Tracker> c;
        c.emplace_back(99);
        c = a;
        assert(c.size() == 3);
        assert(c[1].value == 2);
        assert(Tracker::alive == 9);

        Vector<Tracker>& self_copy = c;
        c = self_copy;
        assert(c.size() == 3);
        assert(c[1].value == 2);

        Vector<Tracker> d(std::move(a));
        assert(a.empty());
        assert(a.data() == nullptr);
        assert(a.capacity() == 0);
        assert(d.size() == 3);
        assert(d[2].value == 3);

        c = std::move(d);
        assert(d.empty());
        assert(d.data() == nullptr);
        assert(c.size() == 3);
        assert(c[0].value == 1);

        Vector<Tracker>& self_move = c;
        c = std::move(self_move);
        assert(c.size() == 3);
        assert(c[0].value == 1);

        Vector<Tracker> e;
        e.emplace_back(77);
        c.swap(e);
        assert(c.size() == 1);
        assert(c[0].value == 77);
        assert(e.size() == 3);
        assert(e[0].value == 1);

        e.swap(e);
        assert(e.size() == 3);
    }
    assert(Tracker::alive == 0);

    {
        Vector<Tracker> v;
        v.reserve(2);
        v.emplace_back(11);
        v.emplace_back(22);
        assert(v.size() == v.capacity());

        v.push_back(v[0]);
        assert(v.size() == 3);
        assert(v[0].value == 11);
        assert(v[1].value == 22);
        assert(v[2].value == 11);

        v.emplace_back(33);
        assert(v.size() == v.capacity());

        v.emplace_back(v[1]);
        assert(v.size() == 5);
        assert(v[4].value == 22);
    }
    assert(Tracker::alive == 0);

    {
        Vector<NoDefault> v;
        v.reserve(4);
        v.emplace_back(5);
        v.emplace_back(6);
        Vector<NoDefault> copy(v);
        assert(copy.size() == 2);
        assert(copy[0].value == 5);
        assert(copy[1].value == 6);
    }

    {
        Vector<MoveOnly> v;
        v.emplace_back(100);
        v.push_back(MoveOnly(200));
        v.emplace_back(300);
        assert(v.size() == 3);
        assert(v[0].value == 100);
        assert(v[1].value == 200);
        assert(v[2].value == 300);

        Vector<MoveOnly> moved(std::move(v));
        assert(v.empty());
        assert(moved.size() == 3);
        assert(moved[2].value == 300);
    }

    {
        Vector<OverAligned> v;
        for (std::int64_t i = 0; i < 10; ++i) {
            v.emplace_back(i, i * 2);
            std::uintptr_t addr = reinterpret_cast<std::uintptr_t>(v.data());
            assert(addr % 64 == 0);
        }
        assert(v.size() == 10);
        assert(v[9].y == 18);
    }

    {
        ThrowingCopy::alive = 0;
        ThrowingCopy::reset(false, 0);

        Vector<ThrowingCopy> v;
        v.reserve(3);
        v.emplace_back(10);
        v.emplace_back(20);
        v.emplace_back(30);
        assert(ThrowingCopy::alive == 3);

        ThrowingCopy::reset(true, 1);
        bool reserve_threw = false;
        try {
            v.reserve(10);
        } catch (const std::runtime_error&) {
            reserve_threw = true;
        }
        assert(reserve_threw);
        assert(v.size() == 3);
        assert(v.capacity() == 3);
        assert(v[0].value == 10);
        assert(v[1].value == 20);
        assert(v[2].value == 30);
        assert(ThrowingCopy::alive == 3);

        ThrowingCopy::reset(true, 1);
        bool copy_threw = false;
        try {
            Vector<ThrowingCopy> broken_copy(v);
        } catch (const std::runtime_error&) {
            copy_threw = true;
        }
        assert(copy_threw);
        assert(ThrowingCopy::alive == 3);

        ThrowingCopy::reset(false, 0);
        Vector<ThrowingCopy> target;
        target.emplace_back(99);
        assert(ThrowingCopy::alive == 4);

        ThrowingCopy::reset(true, 1);
        bool assign_threw = false;
        try {
            target = v;
        } catch (const std::runtime_error&) {
            assign_threw = true;
        }
        assert(assign_threw);
        assert(target.size() == 1);
        assert(target[0].value == 99);
        assert(ThrowingCopy::alive == 4);

        ThrowingCopy::reset(true, 1);
        bool grow_threw = false;
        try {
            v.emplace_back(40);
        } catch (const std::runtime_error&) {
            grow_threw = true;
        }
        assert(grow_threw);
        assert(v.size() == 3);
        assert(v.capacity() == 3);
        assert(v[2].value == 30);
        assert(ThrowingCopy::alive == 4);
    }
    assert(ThrowingCopy::alive == 0);

    std::cout << "All Vector tests passed\n";
    return 0;
}
