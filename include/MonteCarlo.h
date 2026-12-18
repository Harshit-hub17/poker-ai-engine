#ifndef MONTE_CARLO_H
#define MONTE_CARLO_H

#include <random>
#include <string>
#include <vector>

class MonteCarloSimulator {
private:
    std::mt19937 rng;

public:
    explicit MonteCarloSimulator(unsigned int seed = std::random_device{}());

    double estimateEquity(const std::vector<std::string>& holeCards,
                          const std::vector<std::string>& currentBoard,
                          int activeOpponents,
                          int simulations = 1500);

    void runConvergenceExperiment(const std::vector<std::string>& holeCards,
                                  const std::vector<std::string>& currentBoard,
                                  int activeOpponents);
};

#endif
