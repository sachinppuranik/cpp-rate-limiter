cmake_minimum_required(VERSION 3.10)
project(cpp_rate_limiter CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

add_executable(test_rate_limiter tests/test_rate_limiter.cpp)
target_include_directories(test_rate_limiter PRIVATE include)
target_link_libraries(test_rate_limiter PRIVATE Threads::Threads)

enable_testing()
add_test(NAME RateLimiterTests COMMAND test_rate_limiter)
