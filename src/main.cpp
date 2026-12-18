#include <iostream>
#include "PokerEngine.h"

int main() {
    PokerEngine engine;

    std::cout << "Select mode:\n";
    std::cout << "  1. Play 4-Player Texas Hold'em vs Monte Carlo Bots\n";
    std::cout << "  2. Run Monte Carlo Convergence Experiment (O(1/sqrt(N)))\n";
    std::cout << "Choice (1 or 2): ";

    int mode = 1;
    std::cin >> mode;

    if (mode == 2) {
        engine.runConvergenceBenchmark();
        return 0;
    }

    char playAgain = 'y';
    while (playAgain == 'y' || playAgain == 'Y') {
        engine.runHand();
        std::cout << "\n----------------------------------------\n";
        std::cout << "Play another round? (y/n): ";
        std::cin >> playAgain;
        std::cout << "----------------------------------------\n\n";
    }

    std::cout << "Thanks for playing!\n";
    return 0;
}
