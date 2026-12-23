# cpp-primitives

Small C++20 header-only implementations of standard library and concurrency primitives, written to practice memory ownership, object lifetimes, and multithreading.

## Status

- [x] `mini::UniquePtr<T>` and `mini::makeUnique` (`include/mini/unique_ptr.hpp`)
- [x] `mini::SharedPtr<T>` and `mini::makeShared` (`include/mini/shared_ptr.hpp`)
- [x] `mini::Vector<T>` (`include/mini/vector.hpp`)
- [ ] `mini::Optional<T>`
- [ ] `mini::ThreadPool`
- [ ] `mini::SpscRingBuffer<T, N>`

## Build and test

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
