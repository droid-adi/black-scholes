# Black-Scholes Pricer (C++)

A clean, header-only C++17 implementation of the **Black-Scholes-Merton** model with:

- European **call & put pricing**
- Full **Greek set** — Δ, Γ, Θ, ν (vega), ρ
- **Implied volatility** solver (Brent's method)
- **Put-call parity** verification
- CLI pricer, test suite, and volatility surface example
- GitHub Actions CI

---

## Project layout

```
black-scholes/
├── include/
│   └── black_scholes.hpp   # Header-only library (all you need to integrate)
├── src/
│   └── main.cpp            # CLI pricer
├── tests/
│   └── test_bs.cpp         # Self-contained test suite
├── examples/
│   └── vol_surface.cpp     # Strike × tenor price grid + IV round-trip
├── .github/workflows/ci.yml
├── CMakeLists.txt
└── Makefile                # Simple fallback
```

---

## Build

### CMake (recommended)

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

### Makefile

```bash
make          # builds bs_pricer
make test     # builds and runs the test suite
make examples # builds vol_surface
```

---

## Usage

```
./bs_pricer <S> <K> <r> <q> <sigma> <T> [call|put]

  S     - Spot price          (e.g. 100)
  K     - Strike price        (e.g. 105)
  r     - Risk-free rate      (e.g. 0.05 = 5%)
  q     - Dividend yield      (e.g. 0.02 = 2%, use 0 if none)
  sigma - Volatility          (e.g. 0.20 = 20%)
  T     - Time to expiry (yr) (e.g. 0.5 = 6 months)
  type  - 'call' or 'put'     (default: both)
```

**Example** — price an ATM call with 6-month expiry:

```bash
./build/bs_pricer 100 100 0.05 0.0 0.20 0.5 call
```

Output:

```
Black-Scholes Pricer
  S=100  K=100  r=0.05  q=0  σ=0.2  T=0.5yr

====================================================
  European Option  [CALL]
----------------------------------------------------
  Price   : 5.873527
  Delta   : 0.593984
  Gamma   : 0.026505
  Theta   : -0.020936  (per calendar day)
  Vega    : 0.264996   (per 1 vol point)
  Rho     : 0.264218   (per 1 rate point)
  d1      : 0.235702
  d2      : 0.094045
====================================================
```

---

## Library integration

The entire pricing library is a **single header** — just copy `include/black_scholes.hpp` into your project and `#include` it:

```cpp
#include "black_scholes.hpp"

bs::Params p{100, 105, 0.05, 0.0, 0.20, 0.5};

auto call = bs::price(bs::OptionType::Call, p);
std::cout << "Price: " << call.price << "\n";
std::cout << "Delta: " << call.delta << "\n";

// Implied volatility
double market_price = 4.5;
double iv = bs::implied_vol(bs::OptionType::Call, p, market_price);
```

---

## Greeks conventions

| Greek | Definition | Unit |
|-------|-----------|------|
| Delta | ∂V/∂S | dimensionless |
| Gamma | ∂²V/∂S² | per $ |
| Theta | ∂V/∂t | per **calendar day** |
| Vega  | ∂V/∂σ | per **1 vol point** (e.g. 0.01 = 1%) |
| Rho   | ∂V/∂r | per **1 rate point** (e.g. 0.01 = 1%) |

---

## Running tests

```bash
cmake --build build && ctest --test-dir build --output-on-failure
# or
make test
```

Tests verify:
- Hull & White ATM reference values (price, delta, gamma, vega, theta)
- Deep ITM / OTM limits
- Put-call parity across multiple parameter sets
- Implied-vol round-trip accuracy (< 1e-7)
- Input validation / exception handling

---

## References

- Black, F. & Scholes, M. (1973). *The Pricing of Options and Corporate Liabilities.* Journal of Political Economy.
- Merton, R. C. (1973). *Theory of Rational Option Pricing.* Bell Journal of Economics.
- Hull, J. C. *Options, Futures, and Other Derivatives*, 10th ed.
