#include "black_scholes.hpp"

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

// ─── Helpers ────────────────────────────────────────────────────────────────

static void print_separator(char c = '-', int w = 52) {
    std::cout << std::string(w, c) << '\n';
}

static void print_result(const std::string& label, const bs::Result& r,
                         bs::OptionType type) {
    const char* tag = (type == bs::OptionType::Call) ? "CALL" : "PUT";
    print_separator('=');
    std::cout << "  " << label << "  [" << tag << "]\n";
    print_separator();
    std::cout << std::fixed << std::setprecision(6);
    std::cout << "  Price   : " << r.price  << '\n';
    std::cout << "  Delta   : " << r.delta  << '\n';
    std::cout << "  Gamma   : " << r.gamma  << '\n';
    std::cout << "  Theta   : " << r.theta  << "  (per calendar day)\n";
    std::cout << "  Vega    : " << r.vega   << "  (per 1 vol point)\n";
    std::cout << "  Rho     : " << r.rho    << "  (per 1 rate point)\n";
    std::cout << "  d1      : " << r.d1     << '\n';
    std::cout << "  d2      : " << r.d2     << '\n';
    print_separator('=');
}

static void usage(const char* prog) {
    std::cerr
        << "Black-Scholes Pricer\n"
        << "Usage: " << prog << " <S> <K> <r> <q> <sigma> <T> [call|put]\n\n"
        << "  S     - Spot price          (e.g. 100)\n"
        << "  K     - Strike price        (e.g. 105)\n"
        << "  r     - Risk-free rate      (e.g. 0.05 = 5%)\n"
        << "  q     - Dividend yield      (e.g. 0.02 = 2%, use 0 if none)\n"
        << "  sigma - Volatility          (e.g. 0.20 = 20%)\n"
        << "  T     - Time to expiry (yr) (e.g. 0.5 = 6 months)\n"
        << "  type  - 'call' or 'put'     (default: both)\n\n"
        << "Example:\n"
        << "  " << prog << " 100 105 0.05 0.0 0.20 0.5 call\n";
}

// ─── Main ────────────────────────────────────────────────────────────────────

int main(int argc, char* argv[]) {
    if (argc < 7 || argc > 8) {
        usage(argv[0]);
        return EXIT_FAILURE;
    }

    bs::Params p{};
    try {
        p.S     = std::stod(argv[1]);
        p.K     = std::stod(argv[2]);
        p.r     = std::stod(argv[3]);
        p.q     = std::stod(argv[4]);
        p.sigma = std::stod(argv[5]);
        p.T     = std::stod(argv[6]);
    } catch (...) {
        std::cerr << "Error: all numeric arguments must be valid doubles.\n";
        return EXIT_FAILURE;
    }

    std::string type_str = (argc == 8) ? argv[7] : "both";
    for (auto& c : type_str) c = static_cast<char>(std::tolower(c));

    bool do_call = (type_str == "call" || type_str == "both");
    bool do_put  = (type_str == "put"  || type_str == "both");
    if (!do_call && !do_put) {
        std::cerr << "Error: type must be 'call', 'put', or omitted (both).\n";
        return EXIT_FAILURE;
    }

    try {
        p.validate();

        std::cout << "\nBlack-Scholes Pricer\n";
        std::cout << "  S=" << p.S << "  K=" << p.K
                  << "  r=" << p.r << "  q=" << p.q
                  << "  σ=" << p.sigma << "  T=" << p.T << "yr\n\n";

        if (do_call) {
            auto r = bs::price(bs::OptionType::Call, p);
            print_result("European Option", r, bs::OptionType::Call);
        }
        if (do_put) {
            auto r = bs::price(bs::OptionType::Put, p);
            print_result("European Option", r, bs::OptionType::Put);
        }

        // Put-call parity sanity check when both are shown
        if (do_call && do_put) {
            double cp = bs::price(bs::OptionType::Call, p).price;
            double pp = bs::price(bs::OptionType::Put,  p).price;
            double err = bs::put_call_parity_error(p, cp, pp);
            std::cout << "\n  Put-call parity error: " << std::scientific
                      << err << "  (should be ~0)\n\n";
        }
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << '\n';
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
