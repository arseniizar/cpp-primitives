#pragma once

#include <atomic>
#include <cstddef>
#include <utility>

namespace mini {

namespace detail {

struct ControlBlock {
    std::atomic<std::size_t> count_{1};
};

}

template <typename T>
class SharedPtr {
private:
    T* ptr_{nullptr};
    detail::ControlBlock* cb_{nullptr};

public:
    SharedPtr() noexcept = default;

    explicit SharedPtr(T* ptr)
        : ptr_(ptr),
            cb_(ptr ? new detail::ControlBlock{} : nullptr) {
    }

    SharedPtr(const SharedPtr& other) noexcept 
        : ptr_(other.ptr_),
            cb_(other.cb_) {
                if (cb_ != nullptr) {
                    cb_->count_.fetch_add(1);
                }
    }

    SharedPtr& operator=(const SharedPtr& other) noexcept {
        if (this == &other) {
            return *this;
        }
        SharedPtr(other).swap(*this);
        return *this;
    }

    SharedPtr(SharedPtr&& other) noexcept
        : ptr_(std::exchange(other.ptr_, nullptr)),
            cb_(std::exchange(other.cb_, nullptr)) {
    }

    SharedPtr& operator=(SharedPtr&& other) noexcept {
        if (this == &other) {
            return *this;
        }
        SharedPtr(std::move(other)).swap(*this);
        return *this;
    }

    ~SharedPtr() noexcept {
        T* old_ptr = std::exchange(ptr_, nullptr);
        detail::ControlBlock* old_cb = std::exchange(cb_, nullptr);
        if (old_cb == nullptr) {
            return;
        }
        if (old_cb->count_.fetch_sub(1, std::memory_order_acq_rel) == 1) {
            delete old_ptr;
            delete old_cb;
        }
    }

    T* get() const noexcept {
        return ptr_;
    }

    std::size_t use_count() const noexcept {
        return cb_ != nullptr ? cb_->count_.load() : 0;
    }

    void reset(T* ptr = nullptr) {
        SharedPtr(ptr).swap(*this);
    }

    void swap(SharedPtr& other) noexcept {
        std::swap(ptr_, other.ptr_);
        std::swap(cb_, other.cb_);
    }

    T& operator*() const noexcept {
        return *ptr_;
    }

    T* operator->() const noexcept {
        return ptr_;
    }

    explicit operator bool() const noexcept {
        return ptr_ != nullptr;
    }
};

template <typename T, typename... Args>
SharedPtr<T> makeShared(Args&&... args) {
    return SharedPtr<T>(new T(std::forward<Args>(args)...));
}

}
