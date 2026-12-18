#ifndef POKER_ENGINE_H
#define POKER_ENGINE_H

#include <random>
#include <string>
#include <vector>
#include "MonteCarlo.h"
#include "Player.h"

class PokerEngine {
private:
    static constexpr int SMALL_BLIND = 5;
    static constexpr int BIG_BLIND = 10;

    std::vector<std::string> deck;
    const std::vector<std::string> ranks = {"2", "3", "4", "5", "6", "7", "8", "9", "T", "J", "Q", "K", "A"};
    const std::vector<std::string> suits = {"s", "h", "d", "c"};
    std::vector<std::string> board;
    std::vector<Player> players;

    std::mt19937 rng;
    MonteCarloSimulator mc;
    bool humanPlays;
    int botSims = 1500;
    int dealer = 0;

    void initPlayers();
    void buildDeck();
    std::string getSuitSymbol(char s) const;
    void printCardsVisual(const std::vector<std::string>& cardList) const;
    void printStacks() const;

    int countAlive() const;
    int countActiveNonFolded() const;
    int countAbleToBet() const;
    int totalChips() const;
    int nextSeat(int from) const;
    bool isLatePosition(int seat) const;

    int commitChips(Player& p, int amount, int& pot);
    void postBlind(Player& p, int amount, int& pot, const std::string& label);
    void verifyChips(int expected) const;

    std::string getBotDecision(const std::vector<std::string>& holeCards,
                               int activeOpponents,
                               int currentPot,
                               int callAmount,
                               int botChips,
                               bool isLatePosition,
                               bool canRaise);

    void handleBettingRound(int& pot, int& highestBet, int firstToAct);

public:
    explicit PokerEngine(unsigned int seed = std::random_device{}(), bool human = true);

    void runHand();
    void runConvergenceBenchmark();

    void setBotSimulations(int sims) { botSims = sims; }
    int chipsOnTable() const { return totalChips(); }
};

#endif
