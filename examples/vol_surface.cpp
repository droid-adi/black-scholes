// examples/vol_surface.cpp
// Prints a grid of call prices over a strike × time-to-expiry surface.
// Build: g++ -std=c++17 -O2 -I../include examples/vol_surface.cpp -o vol_surface
// Run:   ./vol_surface

#include "black_scholes.hpp"

#include <iomanip>
#include <iostream>
#include <vector>

int main() {
    const double S     = 100.0;
    const double r     = 0.05;
    const double q     = 0.0;
    const double sigma = 0.20;

    const std::vector<double> strikes = {80, 85, 90, 95, 100, 105, 110, 115, 120};
    const std::vector<double> tenors  = {1.0/12, 3.0/12, 6.0/12, 1.0, 2.0};

    std::cout << "\nCall Price Surface  (S=" << S << ", r=" << r
              << ", q=" << q << ", σ=" << sigma << ")\n\n";

    // Header
    std::cout << std::setw(8) << "K \\ T";
    for (double T : tenors)
        std::cout << std::setw(10) << T << "yr";
    std::cout << '\n' << std::string(8 + 12 * tenors.size(), '-') << '\n';

    // Body
    std::cout << std::fixed << std::setprecision(4);
    for (double K : strikes) {
        std::cout << std::setw(8) << K;
        for (double T : tenors) {
            bs::Params p{S, K, r, q, sigma, T};
            double c = bs::price(bs::OptionType::Call, p).price;
            std::cout << std::setw(12) << c;
        }
        std::cout << '\n';
    }

    // Also demonstrate implied-vol back out
    std::cout << "\n\nImplied-vol check (reverse-engineer σ from the prices above):\n";
    std::cout << std::setw(8) << "K" << std::setw(10) << "T" << std::setw(14)
              << "Price" << std::setw(14) << "ImpliedVol" << std::setw(14) << "Error\n";
    std::cout << std::string(60, '-') << '\n';

    std::cout << std::setprecision(6);
    for (double K : {90.0, 100.0, 110.0}) {
        for (double T : {0.25, 0.5, 1.0}) {
            bs::Params p{S, K, r, q, sigma, T};
            double mkt = bs::price(bs::OptionType::Call, p).price;
            double iv  = bs::implied_vol(bs::OptionType::Call, p, mkt);
            std::cout << std::setw(8)  << K
                      << std::setw(10) << T
                      << std::setw(14) << mkt
                      << std::setw(14) << iv
                      << std::setw(14) << std::abs(iv - sigma) << '\n';
        }
    }

    return 0;
}
