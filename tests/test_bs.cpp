// tests/test_bs.cpp
// Minimal self-contained test suite (no external framework required)
// Build:  g++ -std=c++17 -O2 -I../include tests/test_bs.cpp -o test_bs && ./test_bs

#include "black_scholes.hpp"

#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

// ─── Tiny test harness ───────────────────────────────────────────────────────

static int g_passed = 0, g_failed = 0;

static void check(const std::string& name, bool condition,
                  const std::string& extra = "") {
    if (condition) {
        std::cout << "  [PASS] " << name << '\n';
        ++g_passed;
    } else {
        std::cout << "  [FAIL] " << name;
        if (!extra.empty()) std::cout << "  (" << extra << ')';
        std::cout << '\n';
        ++g_failed;
    }
}

static void check_near(const std::string& name, double got, double expected,
                        double tol = 1e-4) {
    bool ok = std::abs(got - expected) <= tol;
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(8)
        << "got=" << got << " expected=" << expected
        << " diff=" << std::abs(got - expected);
    check(name, ok, oss.str());
}

// ─── Reference values (from Hull "Options, Futures…", 10th ed.) ─────────────
// S=100, K=100, r=0.05, q=0, σ=0.20, T=1
// Call = 10.4506,  Put = 5.5735
// Delta_call = 0.6368, Gamma = 0.01876
// Vega (per 1%) = 0.3752, Theta_call/day = -0.01779

static void test_hull_atm() {
    bs::Params p{100, 100, 0.05, 0.0, 0.20, 1.0};

    auto call = bs::price(bs::OptionType::Call, p);
    auto put  = bs::price(bs::OptionType::Put,  p);

    check_near("Hull ATM call price",       call.price, 10.4506, 5e-3);
    check_near("Hull ATM put price",        put.price,   5.5735, 5e-3);
    check_near("Hull ATM call delta",       call.delta,  0.6368, 1e-3);
    check_near("Hull ATM put delta",        put.delta,  -0.3632, 1e-3);
    check_near("Hull ATM gamma",            call.gamma,  0.01876, 1e-4);
    check_near("Hull ATM vega (call)",      call.vega,   0.3752, 1e-3);
    // Theta sign convention: negative = option loses value each day
    check_near("Hull ATM theta call/day",   call.theta, -0.01779, 1e-3);
}

// ─── Deep-ITM call ≈ discounted forward ────────────────────────────────────
static void test_deep_itm_call() {
    bs::Params p{200, 50, 0.05, 0.0, 0.20, 1.0};
    auto c = bs::price(bs::OptionType::Call, p);
    double intrinsic = 200 - 50 * std::exp(-0.05);
    check("Deep ITM call > intrinsic", c.price > intrinsic - 1e-6);
    check_near("Deep ITM call delta ≈ e^{-q·T}", c.delta, 1.0, 1e-2);
}

// ─── Deep-OTM call ≈ 0 ──────────────────────────────────────────────────────
static void test_deep_otm_call() {
    bs::Params p{50, 200, 0.05, 0.0, 0.20, 1.0};
    auto c = bs::price(bs::OptionType::Call, p);
    check_near("Deep OTM call ≈ 0", c.price, 0.0, 1e-6);
}

// ─── Put-call parity ────────────────────────────────────────────────────────
static void test_put_call_parity() {
    std::vector<bs::Params> cases = {
        {100, 100, 0.05, 0.0,  0.20, 1.0},
        {120,  90, 0.03, 0.02, 0.30, 0.5},
        { 80, 100, 0.08, 0.01, 0.40, 2.0},
    };
    for (size_t i = 0; i < cases.size(); ++i) {
        const auto& p = cases[i];
        double cp = bs::price(bs::OptionType::Call, p).price;
        double pp = bs::price(bs::OptionType::Put,  p).price;
        double err = bs::put_call_parity_error(p, cp, pp);
        check_near("Put-call parity case " + std::to_string(i+1), err, 0.0, 1e-10);
    }
}

// ─── Implied vol round-trip ─────────────────────────────────────────────────
static void test_implied_vol() {
    std::vector<double> vols = {0.10, 0.20, 0.30, 0.50, 0.80};
    bs::Params p{100, 105, 0.05, 0.0, 0.0 /*placeholder*/, 0.5};

    for (double v : vols) {
        p.sigma = v;
        double market = bs::price(bs::OptionType::Call, p).price;
        double iv = bs::implied_vol(bs::OptionType::Call, p, market);
        check_near("IV round-trip σ=" + std::to_string(v), iv, v, 1e-7);
    }
}

// ─── Input validation ────────────────────────────────────────────────────────
static void test_validation() {
    auto bad_S     = []{ bs::Params p{-1,100,0.05,0,0.2,1}; p.validate(); };
    auto bad_sigma = []{ bs::Params p{100,100,0.05,0,-0.1,1}; p.validate(); };
    auto bad_T     = []{ bs::Params p{100,100,0.05,0,0.2,-1}; p.validate(); };

    bool caught_S = false, caught_sig = false, caught_T = false;
    try { bad_S();     } catch (...) { caught_S   = true; }
    try { bad_sigma(); } catch (...) { caught_sig = true; }
    try { bad_T();     } catch (...) { caught_T   = true; }

    check("Negative S throws",     caught_S);
    check("Negative sigma throws", caught_sig);
    check("Negative T throws",     caught_T);
}

// ─── Entry point ────────────────────────────────────────────────────────────
int main() {
    std::cout << "\n=== Black-Scholes Test Suite ===\n\n";

    std::cout << "Hull ATM reference values:\n";
    test_hull_atm();

    std::cout << "\nEdge cases:\n";
    test_deep_itm_call();
    test_deep_otm_call();

    std::cout << "\nPut-call parity:\n";
    test_put_call_parity();

    std::cout << "\nImplied volatility round-trip:\n";
    test_implied_vol();

    std::cout << "\nInput validation:\n";
    test_validation();

    std::cout << "\n================================\n";
    std::cout << "  Passed: " << g_passed << '\n';
    std::cout << "  Failed: " << g_failed << '\n';
    std::cout << "================================\n\n";

    return (g_failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
