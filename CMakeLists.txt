cmake_minimum_required(VERSION 3.20)
project(cpp_primitives LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(MINI_ENABLE_ASAN "Enable AddressSanitizer and UndefinedBehaviorSanitizer" ON)
option(MINI_ENABLE_TSAN "Enable ThreadSanitizer" OFF)

if(MINI_ENABLE_ASAN AND MINI_ENABLE_TSAN)
    message(FATAL_ERROR "ASan and TSan cannot be enabled in the same build")
endif()

find_package(Threads REQUIRED)

add_library(mini_primitives INTERFACE)
target_include_directories(mini_primitives INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(mini_primitives INTERFACE cxx_std_20)

enable_testing()

function(mini_add_test name)
    set(target_name "test_${name}")
    add_executable(${target_name} "tests/test_${name}.cpp")
    target_link_libraries(${target_name} PRIVATE mini_primitives Threads::Threads)
    target_include_directories(${target_name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)

    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /permissive-)
        if(MINI_ENABLE_ASAN)
            target_compile_options(${target_name} PRIVATE /fsanitize=address)
        endif()
    else()
        target_compile_options(${target_name} PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wnull-dereference
        )
        if(MINI_ENABLE_ASAN)
            target_compile_options(${target_name} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(${target_name} PRIVATE -fsanitize=address,undefined)
        elseif(MINI_ENABLE_TSAN)
            target_compile_options(${target_name} PRIVATE -fsanitize=thread -fno-omit-frame-pointer)
            target_link_options(${target_name} PRIVATE -fsanitize=thread)
        endif()
    endif()

    add_test(NAME ${name} COMMAND ${target_name})
endfunction()

mini_add_test(unique_ptr)
mini_add_test(shared_ptr)
mini_add_test(vector)
