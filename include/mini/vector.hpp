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

};

}