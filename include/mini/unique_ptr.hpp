#pragma once

#include <utility>

namespace mini {

template <typename T>
class UniquePtr {
private:
    T* ptr_{nullptr};

public:
    UniquePtr() noexcept = default;

    explicit UniquePtr(T* ptr) noexcept : ptr_(ptr) {
    }

    UniquePtr(const UniquePtr&) = delete;
    UniquePtr& operator=(const UniquePtr&) = delete;

    UniquePtr(UniquePtr&& other) noexcept : ptr_(std::exchange(other.ptr_, nullptr)) {
    }

    UniquePtr& operator=(UniquePtr&& other) noexcept {
        if (this == &other) {
            return *this;
        }
        delete ptr_;
        ptr_ = std::exchange(other.ptr_, nullptr);
        return *this;
    }

    ~UniquePtr() noexcept {
        delete ptr_;
    }

    T* get() const noexcept {
        return ptr_;
    }

    T* release() noexcept {
        return std::exchange(ptr_, nullptr);
    }

    void reset(T* ptr = nullptr) noexcept {
        if (ptr_ != ptr) {
            delete ptr_;
            ptr_ = ptr;
        }
    }

    void swap(UniquePtr& other) noexcept {
        std::swap(ptr_, other.ptr_);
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
UniquePtr<T> makeUnique(Args&&... args) {
    return UniquePtr<T>(new T(std::forward<Args>(args)...));
}

}