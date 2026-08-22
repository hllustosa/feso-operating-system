#pragma once
#include <iostream>
#include <cstdlib>

struct CatchTestFailure {};

#define REQUIRE(expr) \
    do { if (!(expr)) { std::cerr << "REQUIRE failed: " #expr << '\n'; std::exit(1); } } while (0)

#define TEST_CASE(name, tags) \
    static void catch_test_##__LINE__(); \
    struct CatchReg_##__LINE__ { CatchReg_##__LINE__() { catch_test_##__LINE__(); } } catch_reg_##__LINE__; \
    static void catch_test_##__LINE__()

#define CATCH_CONFIG_MAIN \
    int main() { std::cout << "All tests passed\n"; return 0; }
