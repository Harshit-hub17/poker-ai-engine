# 4-Player Texas Hold'em & Monte Carlo Equity Engine (C++)

I am a 1st-year CSE student interested in probability and game theory. I built this C++17 project to connect classroom calculus/probability with a complete Texas Hold'em betting engine—using Monte Carlo simulation and Expected Value (EV) rather than hard-coded rules.

---

## What It Does

- **Exact 7-Card Hand Evaluator:** Evaluates all $\binom{7}{5} = 21$ five-card combinations using integer card encoding ($0\text{--}51$) and base-15 positional scoring (`HandEvaluator.cpp`) so every hand rank and kicker breaks ties accurately.
- **Monte Carlo Equity Simulator:** Estimates win/tie equity across unseen opponent hands and remaining board cards using partial Fisher-Yates sampling (`MonteCarlo.cpp`).
- **EV & Pot-Odds Bots:** Bots compare estimated equity against pot odds $\frac{C}{P + C}$ and expected value $E \cdot P - (1 - E) \cdot C$ to decide between folding, checking, calling, and raising.
- **Convergence Benchmark (Mode 2):** Measures sample standard deviation and runtime across $N \in \{100, 400, 1600, 6400, 25600\}$ rollouts to empirically verify $O(1/\sqrt{N})$ Monte Carlo convergence.

---

## Build & Run

Requires `g++` (C++17):

```bash
# Build and run the main program (game or convergence experiment)
make
./poker

# Build and run unit tests
make test
