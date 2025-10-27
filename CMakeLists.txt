
cmake_minimum_required(VERSION 3.14)
project(KTRegex LANGUAGES CXX)

# Use C++17 or newer
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Enable testing
include(CTest)
enable_testing()

# Add your main source code
add_library(regex_lib STATIC
    src/regex.cpp
    src/compile.cpp
    src/matcher.cpp
)

target_include_directories(regex_lib PRIVATE include)

add_executable(regex_bin
    src/main.cpp
)
target_include_directories(regex_bin PRIVATE include)
target_link_libraries(regex_bin PRIVATE regex_lib)

# Fetch GoogleTest
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Add the test target
add_executable(tests
    tests/test_main.cpp
    tests/test_ppp.cpp
    tests/test_match.cpp
    tests/test_transform.cpp
    tests/test_bccompiler.cpp
)

target_link_libraries(tests
    regex_lib
    GTest::gtest_main
)

target_include_directories(tests PRIVATE include src)

# Register test with CTest
include(GoogleTest)
gtest_discover_tests(tests)
