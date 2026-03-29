cmake_minimum_required(VERSION 3.14)
project(black_scholes VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── Compiler warnings ──────────────────────────────────────────────────────
if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

# ── Header-only library target ─────────────────────────────────────────────
add_library(bs_lib INTERFACE)
target_include_directories(bs_lib INTERFACE include)

# ── Main CLI binary ────────────────────────────────────────────────────────
add_executable(bs_pricer src/main.cpp)
target_link_libraries(bs_pricer PRIVATE bs_lib)

# ── Tests ──────────────────────────────────────────────────────────────────
enable_testing()

add_executable(test_bs tests/test_bs.cpp)
target_link_libraries(test_bs PRIVATE bs_lib)

add_test(NAME BlackScholesTests COMMAND test_bs)

# ── Examples ───────────────────────────────────────────────────────────────
add_executable(vol_surface examples/vol_surface.cpp)
target_link_libraries(vol_surface PRIVATE bs_lib)
