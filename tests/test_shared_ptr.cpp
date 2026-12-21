#include "mini/shared_ptr.hpp"
#include "tracker.hpp"

#include <atomic>
#include <cassert>
#include <cstddef>
#include <iostream>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

using mini::SharedPtr;
using mini::makeShared;
using test_util::Tracker;

static_assert(sizeof(SharedPtr<Tracker>) == 2 * sizeof(void*));
static_assert(std::is_nothrow_default_constructible_v<SharedPtr<Tracker>>);
static_assert(std::is_nothrow_copy_constructible_v<SharedPtr<Tracker>>);
static_assert(std::is_nothrow_copy_assignable_v<SharedPtr<Tracker>>);
static_assert(std::is_nothrow_move_constructible_v<SharedPtr<Tracker>>);
static_assert(std::is_nothrow_move_assignable_v<SharedPtr<Tracker>>);
static_assert(!std::is_convertible_v<Tracker*, SharedPtr<Tracker>>);
static_assert(!std::is_convertible_v<SharedPtr<Tracker>, bool>);

struct Node {
    int id;
    SharedPtr<Node> next;

    Node(int node_id, SharedPtr<Node> next_node)
        : id(node_id), next(std::move(next_node)) {
        }
};

struct AtomicPayload {
    std::size_t id;
    std::atomic<std::size_t>* destroyed_count;

    AtomicPayload(std::size_t payload_id, std::atomic<std::size_t>* counter)
        : id(payload_id), destroyed_count(counter) {}

    ~AtomicPayload() noexcept {
        destroyed_count->fetch_add(1, std::memory_order_relaxed);
    }
};

int main() {
    Tracker::resetCounts();

    {
        SharedPtr<Tracker> empty;
        assert(!empty);
        assert(empty.get() == nullptr);
        assert(empty.use_count() == 0);
        assert(Tracker::alive == 0);

        SharedPtr<Tracker> from_null(nullptr);
        assert(!from_null);
        assert(from_null.get() == nullptr);
        assert(from_null.use_count() == 0);

        SharedPtr<Tracker> copied_empty(empty);
        assert(!copied_empty);
        assert(copied_empty.use_count() == 0);

        SharedPtr<Tracker> moved_empty(std::move(from_null));
        assert(!moved_empty);
        assert(moved_empty.use_count() == 0);
    }
    assert(Tracker::alive == 0);

    {
        SharedPtr<Tracker> p1(new Tracker(42));
        const SharedPtr<Tracker>& cref = p1;
        assert(cref);
        assert(cref.get() != nullptr);
        assert(cref.use_count() == 1);
        assert(cref->value == 42);
        assert((*cref).value == 42);
        assert(Tracker::alive == 1);
        
        (*p1).value = 50;
        assert(p1->value == 50); 
    }
    assert(Tracker::alive == 0);
    assert(Tracker::dtors == 1);

    {
        SharedPtr<Tracker> p1(new Tracker(10));
        assert(p1.use_count() == 1);
        assert(Tracker::alive == 1);

        {
            SharedPtr<Tracker> p2(p1);
            assert(p1.use_count() == 2);
            assert(p2.use_count() == 2);
            assert(p1.get() == p2.get());
            assert(Tracker::alive == 1);

            SharedPtr<Tracker> p3 = p2;
            assert(p1.use_count() == 3);
            assert(p3.use_count() == 3);

            p3->value = 99;
            assert((p3->value == 99) && (p2->value == 99));
        }
        assert(p1.use_count() == 1);
        assert(p1->value == 99);
        assert(Tracker::alive == 1);
    }
    assert(Tracker::alive == 0);

    {
        SharedPtr<Tracker> a(new Tracker(10));
        SharedPtr<Tracker> b(new Tracker(20));
        assert(Tracker::alive == 2);

        b = a;
        assert(Tracker::alive == 1);
        assert(a.use_count() == 2);
        assert(b.use_count() == 2);
        assert(a.get() == b.get());
        assert(Tracker::alive == 1);

        SharedPtr<Tracker> empty;
        a = empty;
        assert(!a);
        assert(a.get() == nullptr);
        assert(a.use_count() == 0);
        assert(b.use_count() == 1);
        assert(Tracker::alive == 1);

        b = empty;
        assert(!b);
        assert(b.use_count() == 0);
        assert(Tracker::alive == 0);
    }
    assert(Tracker::alive == 0);

    {
        SharedPtr<Tracker> a(new Tracker(10));
        SharedPtr<Tracker> b(std::move(a));
        assert(!a);
        assert(a.get() == nullptr);
        assert(a.use_count() == 0);
        assert(b);
        assert(b.use_count() == 1);
        assert(b->value == 10);
        assert(Tracker::alive == 1);

        SharedPtr<Tracker> c(new Tracker(20));
        assert(Tracker::alive == 2);

        c = std::move(b);
        assert(!b);
        assert(b.use_count() == 0);
        assert(c);
        assert(c.use_count() == 1);
        assert(c->value == 10);
        assert(Tracker::alive == 1);

        SharedPtr<Tracker>& self_ref = c;
        c = std::move(self_ref);
        assert(c);
        assert(c->value == 10);
        assert(c.use_count() == 1);
        assert(Tracker::alive == 1);

        SharedPtr<Tracker> d(c);
        assert(c.use_count() == 2);
        assert(d.use_count() == 2);

        d = std::move(c);
        assert(!c);
        assert(c.use_count() == 0);
        assert(d);
        assert(d.use_count() == 1);
        assert(d->value == 10);
        assert(Tracker::alive == 1);
    }
    assert(Tracker::alive == 0);

    {
        SharedPtr<Tracker> a(new Tracker(7));
        SharedPtr<Tracker> b(a);
        assert(a.use_count() == 2);

        a.reset();
        assert(!a);
        assert(a.get() == nullptr);
        assert(a.use_count() == 0);
        assert(b.use_count() == 1);
        assert(b->value == 7);
        assert(Tracker::alive == 1);

        b.reset(new Tracker(8));
        assert(Tracker::alive == 1);
        assert(b.use_count() == 1);
        assert(b->value == 8);

        b.reset();
        assert(!b);
        assert(b.use_count() == 0);
        assert(Tracker::alive == 0);

        b.reset();
        assert(!b);
        assert(b.use_count() == 0);
        assert(Tracker::alive == 0);
    }
    assert(Tracker::alive == 0);

    {
        SharedPtr<Tracker> x(new Tracker(1));
        SharedPtr<Tracker> y(new Tracker(2));
        SharedPtr<Tracker> y_copy(y);

        x.swap(y);
        assert(x->value == 2);
        assert(x.use_count() == 2);
        assert(x.get() == y_copy.get());
        assert(y->value == 1);
        assert(y.use_count() == 1);
        assert(Tracker::alive == 2);

        SharedPtr<Tracker> empty;
        y.swap(empty);
        assert(!y);
        assert(y.use_count() == 0);
        assert(empty.use_count() == 1);
        assert(empty->value == 1);

        empty.swap(empty);
        assert(empty.use_count() == 1);
        assert(empty->value == 1);
    }
    assert(Tracker::alive == 0);

    {
        Tracker::resetCounts();
        auto p = makeShared<Tracker>(123);
        assert(p);
        assert(p.use_count() == 1);
        assert(p->value == 123);
        assert(Tracker::alive == 1);
        assert(Tracker::value_ctors == 1);
        assert(Tracker::copy_ctors == 0);
        assert(Tracker::move_ctors == 0);
    }
    assert(Tracker::alive == 0);
    assert(Tracker::dtors == 1);

    {
        auto head = makeShared<Node>(1, makeShared<Node>(2, SharedPtr<Node>{}));
        head = head -> next;
        assert(head);
        assert(head->id == 2);
        assert(head.use_count() == 1);
        assert(!head->next);
    }

    {
        auto head = makeShared<Node>(1, makeShared<Node>(2, SharedPtr<Node>{}));
        head = std::move(head->next);
        assert(head);
        assert(head->id == 2);
        assert(head.use_count() == 1);
        assert(!head->next);
    }

    {
        Tracker::resetCounts();
        SharedPtr<Tracker> shared = makeShared<Tracker>(777);

        std::size_t thread_count = 8;
        std::size_t iterations = 10000;
        std::vector<std::thread> threads{};
        threads.reserve(thread_count);

        for (std::size_t i{}; i < thread_count; ++i) {
            threads.emplace_back([local = shared, iterations]() {
                for (std::size_t j{}; j < iterations; ++j) {
                    SharedPtr<Tracker> c1(local);
                    SharedPtr<Tracker> c2(c1);
                    SharedPtr<Tracker> c3(std::move(c2));
                    assert(!c2);
                    assert(c3->value == 777);
                    assert(c3.use_count() >= 2);
                    c1 = c3;
                    c3.reset();
                    assert(c1->value == 777);
                }
            });
        }

        for (std::thread& t : threads) {
            t.join();
        }

        assert(shared.use_count() == 1);
        assert(shared->value == 777);
        assert(Tracker::alive == 1);
        assert(Tracker::dtors == 0);
    }
    assert(Tracker::alive == 0);
    assert(Tracker::dtors == 1);

    {
        std::atomic<std::size_t> destroyed{0};
        std::size_t object_count = 200;
        std::size_t thread_count = 8;

        std::vector<SharedPtr<AtomicPayload>> items;
        items.reserve(object_count);
        
        for (std::size_t i{}; i < object_count; ++i) {
            items.push_back(makeShared<AtomicPayload>(i, &destroyed));
        }

        std::vector<std::thread> threads;
        threads.reserve(thread_count);
        for (std::size_t i{}; i < thread_count; ++i) {
            std::vector<SharedPtr<AtomicPayload>> worker_items = items;
            threads.emplace_back([batch = std::move(worker_items)]() mutable {
                for (std::size_t j{}; j < batch.size(); ++j) {
                    SharedPtr<AtomicPayload> copy(batch[j]);
                    assert(copy->id == j);
                }
                batch.clear();
            });
        }

        items.clear();

        for (std::thread& t : threads) {
            t.join();
        }

        assert(destroyed.load() == object_count);
    }

    std::cout << "All SharedPtr tests passed\n";
    return 0;
}
