#ifndef POKER_ENGINE_H
#define POKER_ENGINE_H

#include <random>
#include <string>
#include <vector>
#include "MonteCarlo.h"
#include "PokerNode.h"

class PokerEngine {
private:
    std::vector<std::string> deck;
    const std::vector<std::string> ranks = {"2", "3", "4", "5", "6", "7", "8", "9", "T", "J", "Q", "K", "A"};
    const std::vector<std::string> suits = {"s", "h", "d", "c"};
    std::vector<std::string> board;
    std::vector<Player> players;

    std::mt19937 rng;
    MonteCarloSimulator mc;

    void initPlayers();
    void buildDeck();
    std::string getSuitSymbol(char s) const;
    void printCardsVisual(const std::vector<std::string>& cardList) const;
    int countActiveNonFolded() const;
    int countAbleToBet() const;

    std::string getBotDecision(const std::vector<std::string>& holeCards,
                               int activeOpponents,
                               int currentPot,
                               int callAmount,
                               int botChips,
                               bool isLatePosition,
                               bool canRaise);

    void handleBettingRound(int& pot, int& highestBet);

public:
    PokerEngine();
    void runHand();
    void runConvergenceBenchmark();
};

#endif
