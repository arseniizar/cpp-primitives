#pragma once

#include <cstddef>
#include <limits>
#include <memory>
#include <new>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace mini {

template<typename T>
class Vector {
private:
    T* data_{nullptr};
    std::size_t size_{0};
    std::size_t capacity_{0};

    static T* allocateRaw(std::size_t count) {
        if (count == 0) {
            return nullptr;
        }
        if (count > std::numeric_limits<std::size_t>::max() / sizeof(T)) {
            throw std::bad_alloc();
        }
        std::size_t bytes = count * sizeof(T);
        if constexpr (alignof(T) > __STDCPP_DEFAULT_NEW_ALIGNMENT__) {
            return static_cast<T*>(::operator new (bytes, 
                std::align_val_t{alignof(T)}));
        }
        return static_cast<T*>(::operator new (bytes));
    }

    static void deallocateRaw(T* ptr, std::size_t count) noexcept {
        if (ptr == nullptr) {
            return;
        }
        std::size_t bytes = count * sizeof(T);
        if constexpr (alignof(T) > __STDCPP_DEFAULT_NEW_ALIGNMENT__) {
            ::operator delete(ptr, bytes, std::align_val_t{alignof(T)});
            return;
        }
        ::operator delete(ptr, bytes);
    }

    static void destroyRange(T* ptr, std::size_t count) noexcept {
        if constexpr (!std::is_trivially_destructible_v<T>) {
            for (std::size_t i = count; i > 0; --i) {
                std::destroy_at(ptr + (i - 1));
            }
        }
    }

public:
    Vector() noexcept = default;

    Vector(const Vector& other) : data_(allocateRaw(other.size_)), size_(0), capacity_(other.size_) {
        try {
            for (std::size_t i{}; i < other.size_; ++i) {
                std::construct_at(data_ + i, other.data_[i]);
                ++size_;
            }
        } catch (...) {
            destroyRange(data_, size_);
            deallocateRaw(data_, capacity_);
            data_ = nullptr;
            size_ = 0;
            capacity_ = 0;
            throw;
        }
    }

    Vector& operator=(const Vector& other) {
        if (this == &other) {
            return *this;
        }
        Vector(other).swap(*this);
        return *this;
    }

    Vector(Vector&& other) noexcept
        : data_(std::exchange(other.data_, nullptr)),
          size_(std::exchange(other.size_, 0)),
          capacity_(std::exchange(other.capacity_, 0)) {
    }

    Vector& operator=(Vector&& other) noexcept {
        if (this == &other) {
            return *this;
        }

        Vector(std::move(other)).swap(*this);
        return *this;
    }
    
    ~Vector() noexcept {
        clear();
        deallocateRaw(data_, capacity_);
        data_ = nullptr;
        capacity_ = 0;
    }

    std::size_t size() const noexcept {
        return size_;
    }

    std::size_t capacity() const noexcept {
        return capacity_;
    }

    bool empty() const noexcept {
        return size_ == 0;
    }

    void reserve(std::size_t new_cap) {
        if (new_cap <= capacity_) {
            return;
        }
        T* new_data = allocateRaw(new_cap);
        std::size_t built = 0;
        try {
            for (; built < size_; ++built) {
                std::construct_at(new_data + built, std::move_if_noexcept(data_[built]));
            }
        } catch (...) {
            destroyRange(new_data, built);
            deallocateRaw(new_data, new_cap);
            throw;
        }
        destroyRange(data_, size_);
        deallocateRaw(data_, capacity_);
        data_ = new_data;
        capacity_ = new_cap;
    }

    template<typename... Args>
    T& emplace_back(Args&&... args) {
        if (size_ < capacity_) {
            T* elem = std::construct_at(data_ + size_, std::forward<Args>(args)...);
            ++size_;
            return *elem;
        }

        std::size_t new_cap = capacity_ == 0 ? 1 : capacity_ * 2;
        T* new_data = allocateRaw(new_cap);
        T* new_elem = nullptr;
        std::size_t built = 0;
        try {
            new_elem = std::construct_at(new_data + size_, std::forward<Args>(args)...);
            for (; built < size_; ++built) {
                std::construct_at(new_data + built, std::move_if_noexcept(data_[built]));
            }
        } catch (...) {
            destroyRange(new_data, built);
            if (new_elem != nullptr) {
                std::destroy_at(new_elem);
            }
            deallocateRaw(new_data, new_cap);
            throw;
        }

        destroyRange(data_, size_);
        deallocateRaw(data_, capacity_);
        data_ = new_data;
        capacity_ = new_cap;
        ++size_;
        return *new_elem;
    }

    void push_back(const T& value) {
        emplace_back(value);
    }

    void push_back(T&& value) {
        emplace_back(std::move(value));
    }

    void pop_back() noexcept {
        --size_;
        std::destroy_at(data_ + size_);
    }

    void clear() noexcept {
        std::size_t old_size = std::exchange(size_, 0);
        destroyRange(data_, old_size);
    }

    void swap(Vector& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    T& operator[](std::size_t index) noexcept {
        return data_[index];
    }

    const T& operator[](std::size_t index) const noexcept {
        return data_[index];
    }

    T& at(std::size_t index) {
        if (index >= size_) {
            throw std::out_of_range("Vector::at index out of range");
        }
        return data_[index];
    }

    const T& at(std::size_t index) const {
        if (index >= size_) {
            throw std::out_of_range("Vector::at index out of range");
        }
        return data_[index];
    }

    T& front() noexcept {
        return data_[0];
    }

    const T& front() const noexcept {
        return data_[0];
    }

    T& back() noexcept {
        return data_[size_ - 1];
    }

    const T& back() const noexcept {
        return data_[size_ - 1];
    }

    T* data() noexcept {
        return data_;
    }

    const T* data() const noexcept {
        return data_;
    }

    T* begin() noexcept {
        return data_;
    }
    
    const T* begin() const noexcept {
        return data_;
    }

    T* end() noexcept {
        return data_ + size_;
    }

    const T* end() const noexcept {
        return data_ + size_;
    }
};

}