#include "MonteCarlo.h"
#include "HandEvaluator.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>

MonteCarloSimulator::MonteCarloSimulator(unsigned int seed) : rng(seed) {}

double MonteCarloSimulator::estimateEquity(const std::vector<std::string>& holeCards,
                                           const std::vector<std::string>& currentBoard,
                                           int activeOpponents,
                                           int simulations) {
    if (holeCards.size() != 2) {
        throw std::invalid_argument("estimateEquity needs exactly two hole cards");
    }
    if (currentBoard.size() > 5) {
        throw std::invalid_argument("board can't have more than 5 cards");
    }
    if (simulations <= 0) {
        throw std::invalid_argument("simulations must be positive");
    }

    bool used[52] = {false};
    int myCards[7];
    int boardCount = static_cast<int>(currentBoard.size());

    auto take = [&](const std::string& s) {
        int c = HandEvaluator::cardToInt(s);
        if (used[c]) throw std::invalid_argument("duplicate card: " + s);
        used[c] = true;
        return c;
    };

    myCards[0] = take(holeCards[0]);
    myCards[1] = take(holeCards[1]);
    for (int i = 0; i < boardCount; ++i) {
        myCards[2 + i] = take(currentBoard[i]);
    }

    if (activeOpponents <= 0) return 1.0;

    int rem[52];
    int remCount = 0;
    for (int c = 0; c < 52; ++c) {
        if (!used[c]) rem[remCount++] = c;
    }

    int needed = (5 - boardCount) + (2 * activeOpponents);
    if (needed > remCount) {
        throw std::invalid_argument("not enough cards left in the deck for that many opponents");
    }
    double totalEquity = 0.0;

    for (int sim = 0; sim < simulations; ++sim) {
        for (int i = 0; i < needed; ++i) {
            std::uniform_int_distribution<int> dist(i, remCount - 1);
            std::swap(rem[i], rem[dist(rng)]);
        }

        int ptr = 0;
        for (int b = boardCount; b < 5; ++b) {
            myCards[2 + b] = rem[ptr++];
        }

        int myScore = HandEvaluator::evaluate7Cards(myCards);
        int bestOppScore = -1;
        int tiedWithMe = 0;

        int oppCards[7];
        for (int b = 0; b < 5; ++b) oppCards[2 + b] = myCards[2 + b];

        for (int opp = 0; opp < activeOpponents; ++opp) {
            oppCards[0] = rem[ptr++];
            oppCards[1] = rem[ptr++];
            int oppScore = HandEvaluator::evaluate7Cards(oppCards);
            if (oppScore > bestOppScore) bestOppScore = oppScore;
            if (oppScore == myScore) tiedWithMe++;
        }

        if (myScore > bestOppScore) {
            totalEquity += 1.0;
        } else if (myScore == bestOppScore) {
            totalEquity += 1.0 / (1.0 + tiedWithMe);
        }
    }

    return totalEquity / simulations;
}

void MonteCarloSimulator::runConvergenceExperiment(const std::vector<std::string>& holeCards,
                                                   const std::vector<std::string>& currentBoard,
                                                   int activeOpponents) {
    const int sampleSizes[] = {100, 400, 1600, 6400, 25600};
    const int trials = 10;

    std::cout << "\n=== Monte Carlo Convergence Experiment ===\n";
    std::cout << "Hand: " << holeCards[0] << " " << holeCards[1]
              << " | Opponents: " << activeOpponents
              << " | Trials per N: " << trials << "\n\n";

    std::cout << std::left
              << std::setw(10) << "N"
              << std::setw(15) << "Mean Equity"
              << std::setw(15) << "Sample StdDev"
              << std::setw(15) << "Avg Time (ms)" << "\n";
    std::cout << std::string(55, '-') << "\n";

    for (int N : sampleSizes) {
        std::vector<double> results;
        results.reserve(trials);

        auto tStart = std::chrono::high_resolution_clock::now();
        for (int t = 0; t < trials; ++t) {
            results.push_back(estimateEquity(holeCards, currentBoard, activeOpponents, N));
        }
        auto tEnd = std::chrono::high_resolution_clock::now();
        double avgMs = std::chrono::duration<double, std::milli>(tEnd - tStart).count() / trials;

        double sum = 0.0;
        for (double x : results) sum += x;
        double mean = sum / trials;

        double sqDiff = 0.0;
        for (double x : results) sqDiff += (x - mean) * (x - mean);
        double stdDev = std::sqrt(sqDiff / (trials - 1));

        std::cout << std::left
                  << std::setw(10) << N
                  << std::setw(15) << std::fixed << std::setprecision(4) << mean
                  << std::setw(15) << std::fixed << std::setprecision(5) << stdDev
                  << std::setw(15) << std::fixed << std::setprecision(2) << avgMs << "\n";
    }
    std::cout << "\nNotice: Multiplying N by 4 cuts StdDev roughly in half (1 / sqrt(N) scaling).\n";
}
