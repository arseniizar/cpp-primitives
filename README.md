# cpp-primitives

From-scratch C++20 implementations of core standard library and concurrency primitives, built cross-platform with CMake and CTest (Linux, macOS, Windows MSVC) and verified with strict warnings and sanitizers (`ASan`, `UBSan`, `TSan`).

## Layout

- `include/mini/` - header-only C++20 implementations (`mini_primitives` CMake `INTERFACE` target)
- `tests/` - unit tests and `Tracker` object-lifetime instrumentation
- `CMakeLists.txt` - cross-platform CMake and CTest configuration (generates `compile_commands.json`)

## Roadmap

1. `UniquePtr<T>` (`include/mini/unique_ptr.hpp`) - RAII ownership, move-only semantics, `std::exchange`, `std::forward`
2. `SharedPtr<T>` (`include/mini/shared_ptr.hpp`) - control block, Rule of Five, thread-safe reference counting
3. `Vector<T>` (`include/mini/vector.hpp`) - `std::allocator`, `std::construct_at`, `std::destroy_at`, exception-safe growth
4. `Optional<T>` (`include/mini/optional.hpp`) - aligned stack storage (`alignas(T) std::byte`), placement construction, zero heap allocations
5. `ThreadPool` (`include/mini/thread_pool.hpp`) - worker threads, `std::mutex`, `std::condition_variable`, graceful drain
6. `SpscRingBuffer<T, Capacity>` (`include/mini/spsc_ring_buffer.hpp`) - lock-free `std::atomic` acquire/release, `alignas(64)` cache-line padding

## Build and Test (CMake + Ninja)

```bash
cmake -S . -B build -G Ninja -DMINI_ENABLE_ASAN=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

ThreadSanitizer build (Linux and macOS):

```bash
cmake -S . -B build-tsan -G Ninja -DMINI_ENABLE_ASAN=OFF -DMINI_ENABLE_TSAN=ON
cmake --build build-tsan
ctest --test-dir build-tsan --output-on-failure
```
