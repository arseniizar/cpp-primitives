#include "mini/unique_ptr.hpp"
#include "tracker.hpp"

#include <cassert>
#include <iostream>
#include <type_traits>
#include <utility>

using mini::UniquePtr;
using mini::makeUnique;
using test_util::Tracker;

static_assert(sizeof(UniquePtr<Tracker>) == sizeof(void*));
static_assert(!std::is_copy_constructible_v<UniquePtr<Tracker>>);
static_assert(!std::is_copy_assignable_v<UniquePtr<Tracker>>);
static_assert(std::is_nothrow_move_constructible_v<UniquePtr<Tracker>>);
static_assert(std::is_nothrow_move_assignable_v<UniquePtr<Tracker>>);
static_assert(!std::is_convertible_v<Tracker*, UniquePtr<Tracker>>);
static_assert(!std::is_convertible_v<UniquePtr<Tracker>, bool>);

int main() {
    Tracker::resetCounts();

    {
        UniquePtr<Tracker> empty;
        assert(!empty);
        assert(empty.get() == nullptr);
        assert(Tracker::alive == 0);
    }

    {
        UniquePtr<Tracker> p1(new Tracker(42));
        assert(static_cast<bool>(p1));
        assert(p1.get() != nullptr);
        assert(p1->value == 42);
        assert((*p1).value == 42);
        assert(Tracker::alive == 1);

        (*p1).value = 50;
        assert(p1->value == 50);
    }
    assert(Tracker::alive == 0);

    {
        UniquePtr<Tracker> a(new Tracker(10));
        UniquePtr<Tracker> b(std::move(a));
        assert(!a);
        assert(a.get() == nullptr);
        assert(static_cast<bool>(b));
        assert(b->value == 10);
        assert(Tracker::alive == 1);

        UniquePtr<Tracker> c(new Tracker(20));
        assert(Tracker::alive == 2);

        c = std::move(b);
        assert(!b);
        assert(static_cast<bool>(c));
        assert(c->value == 10);
        assert(Tracker::alive == 1);

        UniquePtr<Tracker>& self_ref = c;
        c = std::move(self_ref);
        assert(static_cast<bool>(c));
        assert(c->value == 10);
        assert(Tracker::alive == 1);
    }
    assert(Tracker::alive == 0);

    {
        UniquePtr<Tracker> p(new Tracker(7));
        p.reset(new Tracker(8));
        assert(Tracker::alive == 1);
        assert(p->value == 8);

        p.reset(p.get());
        assert(Tracker::alive == 1);
        assert(p->value == 8);

        p.reset();
        assert(!p);
        assert(Tracker::alive == 0);
    }

    {
        UniquePtr<Tracker> p(new Tracker(99));
        Tracker* raw = p.release();
        assert(!p);
        assert(p.get() == nullptr);
        assert(raw != nullptr);
        assert(raw->value == 99);
        assert(Tracker::alive == 1);
        delete raw;
        assert(Tracker::alive == 0);
    }

    {
        UniquePtr<Tracker> x(new Tracker(1));
        UniquePtr<Tracker> y(new Tracker(2));
        x.swap(y);
        assert(x->value == 2);
        assert(y->value == 1);
        assert(Tracker::alive == 2);
    }
    assert(Tracker::alive == 0);

    {
        auto p = makeUnique<Tracker>(123);
        assert(static_cast<bool>(p));
        assert(p->value == 123);
        assert(Tracker::alive == 1);
        assert(Tracker::copy_ctors == 0);
        assert(Tracker::move_ctors == 0);
    }
    assert(Tracker::alive == 0);

    std::cout << "All UniquePtr tests passed\n";
    return 0;
}
