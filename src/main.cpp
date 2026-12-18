#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <random>
#include <limits>
#include "PokerNode.h"

class HoldemEngine {
private:
    std::vector<std::string> deck;
    const std::vector<std::string> ranks = {"2", "3", "4", "5", "6", "7", "8", "9", "T", "J", "Q", "K", "A"};
    const std::vector<std::string> suits = {"s", "h", "d", "c"};
    std::vector<std::string> board;
    std::vector<Player> players;
    std::mt19937 rng;

    const std::string C_RED = "\033[1;31m";
    const std::string C_WHT = "\033[1;37m";
    const std::string C_GRN = "\033[1;32m";
    const std::string C_RST = "\033[0m";

    static constexpr int BASE15_5 = 759375; 

    void initPlayers() {
        players.clear();
        std::vector<std::string> names = {"You (Player 1)", "Alpha", "Bravo", "Charlie"};
        for (int i = 0; i < 4; ++i) {
            Player p;
            p.id = i;
            p.name = names[i];
            p.chips = 1000;
            players.push_back(p);
        }
    }

    void buildDeck() {
        deck.clear();
        for (const auto& r : ranks) {
            for (const auto& s : suits) {
                deck.push_back(r + s);
            }
        }
    }

    std::string getSuitSymbol(char s) const {
        if (s == 's') return "♠";
        if (s == 'h') return "♥";
        if (s == 'd') return "♦";
        return "♣";
    }

    void printCardsVisual(const std::vector<std::string>& cardList) const {
        std::string l1 = "", l2 = "", l3 = "", l4 = "";
        for (const auto& card : cardList) {
            std::string r = card.substr(0, 1);
            char s_type = card[1];
            std::string sym = getSuitSymbol(s_type);
            std::string color = (s_type == 'h' || s_type == 'd') ? C_RED : C_WHT;

            l1 += color + " ┌───┐ " + C_RST;
            l2 += color + " │" + r + "  │ " + C_RST;
            l3 += color + " │  " + sym + "│ " + C_RST;
            l4 += color + " └───┘ " + C_RST;
        }
        std::cout << l1 << "\n" << l2 << "\n" << l3 << "\n" << l4 << "\n";
    }

    int cardToInt(const std::string& card) const {
        int r = 0;
        char rc = card[0];
        if (rc >= '2' && rc <= '9') r = rc - '2';
        else if (rc == 'T') r = 8;
        else if (rc == 'J') r = 9;
        else if (rc == 'Q') r = 10;
        else if (rc == 'K') r = 11;
        else if (rc == 'A') r = 12;

        int s = 0;
        char sc = card[1];
        if (sc == 's') s = 0;
        else if (sc == 'h') s = 1;
        else if (sc == 'd') s = 2;
        else s = 3;

        return r * 4 + s;
    }

    int evaluate5Cards(const int c[5]) const {
        int freq[13] = {0};
        int suit[4] = {0};
        int minR = 13, maxR = -1;

        for (int i = 0; i < 5; ++i) {
            int r = c[i] / 4;
            int s = c[i] % 4;
            freq[r]++;
            suit[s]++;
            if (r < minR) minR = r;
            if (r > maxR) maxR = r;
        }

        bool isFlush = (suit[0] == 5 || suit[1] == 5 || suit[2] == 5 || suit[3] == 5);

        int groups[5][2];
        int gCount = 0;
        for (int r = 12; r >= 0; --r) {
            if (freq[r] > 0) {
                groups[gCount][0] = freq[r];
                groups[gCount][1] = r;
                gCount++;
            }
        }

        for (int i = 0; i < gCount - 1; ++i) {
            for (int j = i + 1; j < gCount; ++j) {
                if (groups[j][0] > groups[i][0] ||
                    (groups[j][0] == groups[i][0] && groups[j][1] > groups[i][1])) {
                    std::swap(groups[i][0], groups[j][0]);
                    std::swap(groups[i][1], groups[j][1]);
                }
            }
        }

        bool isStraight = false;
        int straightHigh = 0;
        if (gCount == 5) {
            if (maxR - minR == 4) {
                isStraight = true;
                straightHigh = maxR;
            } else if (freq[12] && freq[0] && freq[1] && freq[2] && freq[3]) {
                isStraight = true;
                straightHigh = 3;
            }
        }

        int cat = 0;
        if (isStraight && isFlush) cat = 8;
        else if (groups[0][0] == 4) cat = 7;
        else if (groups[0][0] == 3 && groups[1][0] == 2) cat = 6;
        else if (isFlush) cat = 5;
        else if (isStraight) cat = 4;
        else if (groups[0][0] == 3) cat = 3;
        else if (groups[0][0] == 2 && groups[1][0] == 2) cat = 2;
        else if (groups[0][0] == 2) cat = 1;
        else cat = 0;

        int score = cat;
        if (isStraight) {
            score = score * 15 + straightHigh;
            for (int i = 1; i < 5; ++i) score *= 15;
        } else {
            for (int i = 0; i < 5; ++i) {
                int rk = (i < gCount) ? groups[i][1] : 0;
                score = score * 15 + rk;
            }
        }
        return score;
    }

    int evaluate7Cards(const int cards[7]) const {
        int best = -1;
        int hand[5];
        for (int skip1 = 0; skip1 < 7; ++skip1) {
            for (int skip2 = skip1 + 1; skip2 < 7; ++skip2) {
                int idx = 0;
                for (int k = 0; k < 7; ++k) {
                    if (k != skip1 && k != skip2) {
                        hand[idx++] = cards[k];
                    }
                }
                int val = evaluate5Cards(hand);
                if (val > best) best = val;
            }
        }
        return best;
    }

    std::string scoreToName(int score) const {
        int cat = score / BASE15_5;
        switch (cat) {
            case 8: return "Straight Flush";
            case 7: return "Four of a Kind";
            case 6: return "Full House";
            case 5: return "Flush";
            case 4: return "Straight";
            case 3: return "Three of a Kind";
            case 2: return "Two Pair";
            case 1: return "One Pair";
            default: return "High Card";
        }
    }

    int countActiveNonFolded() const {
        int cnt = 0;
        for (const auto& p : players) {
            if (!p.isEliminated && !p.folded) cnt++;
        }
        return cnt;
    }

    int countAbleToBet() const {
        int cnt = 0;
        for (const auto& p : players) {
            if (!p.isEliminated && !p.folded && !p.isAllIn && p.chips > 0) cnt++;
        }
        return cnt;
    }

public:
    HoldemEngine() : rng(std::random_device{}()) {
        initPlayers();
    }

    double runMonteCarlo(const std::vector<std::string>& myHoleCards,
                         const std::vector<std::string>& currentBoard,
                         int activeOpponents,
                         int simulations = 1500) {
        if (activeOpponents <= 0) return 1.0;

        bool used[52] = {false};
        int myCards[7];
        int boardCount = static_cast<int>(currentBoard.size());

        myCards[0] = cardToInt(myHoleCards[0]);
        myCards[1] = cardToInt(myHoleCards[1]);
        used[myCards[0]] = true;
        used[myCards[1]] = true;

        for (int i = 0; i < boardCount; ++i) {
            myCards[2 + i] = cardToInt(currentBoard[i]);
            used[myCards[2 + i]] = true;
        }

        int rem[52];
        int remCount = 0;
        for (int c = 0; c < 52; ++c) {
            if (!used[c]) rem[remCount++] = c;
        }

        int cardsNeededFromDeck = (5 - boardCount) + (2 * activeOpponents);
        double totalEquity = 0.0;

        for (int sim = 0; sim < simulations; ++sim) {
            
            for (int i = 0; i < cardsNeededFromDeck; ++i) {
                std::uniform_int_distribution<int> dist(i, remCount - 1);
                std::swap(rem[i], rem[dist(rng)]);
            }

            int ptr = 0;
                for (int b = boardCount; b < 5; ++b) {
                myCards[2 + b] = rem[ptr++];
            }

            int myScore = evaluate7Cards(myCards);
            int bestOppScore = -1;
            int tiedWithMe = 0;

            int oppCards[7];
            for (int b = 0; b < 5; ++b) oppCards[2 + b] = myCards[2 + b];

            for (int opp = 0; opp < activeOpponents; ++opp) {
                oppCards[0] = rem[ptr++];
                oppCards[1] = rem[ptr++];
                int oppScore = evaluate7Cards(oppCards);
                if (oppScore > bestOppScore) {
                    bestOppScore = oppScore;
                }
                if (oppScore == myScore) {
                    tiedWithMe++;
                }
            }

            if (myScore > bestOppScore) {
                totalEquity += 1.0;
            } else if (myScore == bestOppScore) {
                totalEquity += 1.0 / (1.0 + tiedWithMe);
            }
        }

        return totalEquity / simulations;
    }

    std::string getBotDecision(const std::vector<std::string>& myHoleCards,
                               const std::vector<std::string>& currentBoard,
                               int activeOpponents,
                               int currentPot,
                               int callAmount,
                               int botChips,
                               bool isLatePosition,
                               bool canRaise) {
        double equity = runMonteCarlo(myHoleCards, currentBoard, activeOpponents, 1500);
        double potOdds = (callAmount == 0) ? 0.0 : (static_cast<double>(callAmount) / (currentPot + callAmount));
        double ev = (equity * currentPot) - ((1.0 - equity) * callAmount);
        double requiredEquity = isLatePosition ? 0.35 : 0.42;

        std::uniform_real_distribution<double> dist(0.0, 1.0);
        double roll = dist(rng);

        if (canRaise && botChips > callAmount) {
            if (equity >= requiredEquity + 0.15) {
                int raiseAmt = std::min(botChips - callAmount, std::max(20, currentPot / 2));
                if (raiseAmt > 0) return "RAISE " + std::to_string(raiseAmt);
            }
            if (equity >= requiredEquity && roll < 0.30 && callAmount < botChips / 3) {
                int raiseAmt = std::min(botChips - callAmount, std::max(10, currentPot / 3));
                if (raiseAmt > 0) return "RAISE " + std::to_string(raiseAmt);
            }
            if (isLatePosition && roll < 0.08 && callAmount == 0) {
                int bluffAmt = std::min(botChips, std::max(10, currentPot / 3));
                if (bluffAmt > 0) return "RAISE " + std::to_string(bluffAmt);
            }
        }

        if (callAmount == 0) return "CHECK";
        if (equity >= requiredEquity || ev > 0 || equity > potOdds) return "CALL";
        return "FOLD";
    }

    void handleBettingRound(int& pot, int& highestBet) {
        if (countActiveNonFolded() <= 1 || countAbleToBet() <= 1) return;

        std::vector<bool> acted(players.size(), false);
        int raisesThisRound = 0;
        const int MAX_RAISES = 3;
        size_t idx = 0;

        while (true) {
            if (countActiveNonFolded() <= 1) break;
            
            bool anyoneLeft = false;
            for (size_t i = 0; i < players.size(); ++i) {
                const auto& p = players[i];
                if (!p.isEliminated && !p.folded && !p.isAllIn && p.chips > 0) {
                    if (!acted[i] || p.currentBet < highestBet) {
                        anyoneLeft = true;
                        break;
                    }
                }
            }
            if (!anyoneLeft) break;

            auto& p = players[idx];
            if (!p.isEliminated && !p.folded && !p.isAllIn && p.chips > 0 &&
                (!acted[idx] || p.currentBet < highestBet)) {

                int amountToCall = highestBet - p.currentBet;
                acted[idx] = true;

                if (p.id == 0) { 
                    std::cout << "\n----------------------------------------\n";
                    std::cout << "YOUR POCKET HAND:\n";
                    printCardsVisual(p.holeCards);
                    std::cout << "Pot: $" << pot << " | To Call: $" << std::min(amountToCall, p.chips)
                              << " | Your Chips: $" << p.chips << "\n";
                    std::cout << "Choose -> (c)heck/call, (r)aise, (f)old, (a)ll-in: ";

                    char choice;
                    std::cin >> choice;

                    if (choice == 'f' || choice == 'F') {
                        p.folded = true;
                        std::cout << "You folded.\n";
                    } else if ((choice == 'r' || choice == 'R') && p.chips > amountToCall) {
                        int raiseBy;
                        std::cout << "Enter amount to raise BY (min $10, max $" << (p.chips - amountToCall) << "): ";
                        while (!(std::cin >> raiseBy) || raiseBy <= 0) {
                            std::cin.clear();
                            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                            std::cout << "Invalid input. Enter a positive integer: ";
                        }
                        int maxExtra = p.chips - amountToCall;
                        if (raiseBy > maxExtra) raiseBy = maxExtra;

                        int totalPay = amountToCall + raiseBy;
                        p.chips -= totalPay;
                        p.currentBet += totalPay;
                        p.totalHandBet += totalPay;
                        pot += totalPay;
                        if (p.chips == 0) p.isAllIn = true;

                        if (p.currentBet > highestBet) {
                            highestBet = p.currentBet;
                            raisesThisRound++;
                            for (size_t j = 0; j < players.size(); ++j) {
                                if (j != idx) acted[j] = false;
                            }
                        }
                        std::cout << "You raise by $" << raiseBy << (p.isAllIn ? " (ALL-IN!)" : "") << "\n";
                    } else if (choice == 'a' || choice == 'A') {
                        int allInAmt = p.chips;
                        p.chips = 0;
                        p.currentBet += allInAmt;
                        p.totalHandBet += allInAmt;
                        pot += allInAmt;
                        p.isAllIn = true;
                        if (p.currentBet > highestBet) {
                            highestBet = p.currentBet;
                            raisesThisRound++;
                            for (size_t j = 0; j < players.size(); ++j) {
                                if (j != idx) acted[j] = false;
                            }
                        }
                        std::cout << "You shoved ALL-IN for $" << allInAmt << "!\n";
                    } else {
                        int actualCall = std::min(p.chips, amountToCall);
                        p.chips -= actualCall;
                        p.currentBet += actualCall;
                        p.totalHandBet += actualCall;
                        pot += actualCall;
                        if (p.chips == 0) p.isAllIn = true;
                        if (actualCall == 0) std::cout << "You check.\n";
                        else std::cout << "You call $" << actualCall << (p.isAllIn ? " (ALL-IN!)" : "") << ".\n";
                    }
                } else { 
                    int activeOpponents = countActiveNonFolded() - 1;
                    bool isLatePos = (idx >= players.size() / 2);
                    bool canRaise = (raisesThisRound < MAX_RAISES) && (countAbleToBet() > 1);

                    std::string decision = getBotDecision(
                        p.holeCards, board, activeOpponents, pot,
                        std::min(amountToCall, p.chips), p.chips, isLatePos, canRaise
                    );

                    if (decision == "FOLD") {
                        p.folded = true;
                        std::cout << p.name << " folds.\n";
                    } else if (decision == "CHECK") {
                        std::cout << p.name << " checks.\n";
                    } else if (decision == "CALL") {
                        int actualCall = std::min(p.chips, amountToCall);
                        p.chips -= actualCall;
                        p.currentBet += actualCall;
                        p.totalHandBet += actualCall;
                        pot += actualCall;
                        if (p.chips == 0) p.isAllIn = true;
                        std::cout << p.name << " calls $" << actualCall << (p.isAllIn ? " (ALL-IN!)" : "") << ".\n";
                    } else if (decision.rfind("RAISE ", 0) == 0) {
                        int raiseBy = std::stoi(decision.substr(6));
                        int totalPay = std::min(p.chips, amountToCall + raiseBy);
                        p.chips -= totalPay;
                        p.currentBet += totalPay;
                        p.totalHandBet += totalPay;
                        pot += totalPay;
                        if (p.chips == 0) p.isAllIn = true;

                        if (p.currentBet > highestBet) {
                            highestBet = p.currentBet;
                            raisesThisRound++;
                            for (size_t j = 0; j < players.size(); ++j) {
                                if (j != idx) acted[j] = false;
                            }
                        }
                        std::cout << p.name << " raises by $" << raiseBy << (p.isAllIn ? " (ALL-IN!)" : "") << "!\n";
                    }
                }
            }

            idx = (idx + 1) % players.size();
        }

        for (auto& p : players) {
            p.currentBet = 0;
        }
    }

    void runHand() {
        
        int alive = 0;
        for (auto& p : players) {
            if (p.chips <= 0) p.isEliminated = true;
            if (!p.isEliminated) alive++;
        }
        if (players[0].isEliminated || alive < 2) {
            std::cout << "\n[Table Reset: All players start fresh with $1000 chips!]\n";
            initPlayers();
        }

        board.clear();
        for (auto& p : players) {
            p.holeCards.clear();
            p.folded = false;
            p.isAllIn = false;
            p.currentBet = 0;
            p.totalHandBet = 0;
        }

        buildDeck();
        std::shuffle(deck.begin(), deck.end(), rng);
        
        int pot = 0;
        const int ANTE = 10;
        for (auto& p : players) {
            if (!p.isEliminated) {
                int pay = std::min(p.chips, ANTE);
                p.chips -= pay;
                p.totalHandBet += pay;
                pot += pay;
                if (p.chips == 0) p.isAllIn = true;
            }
        }

        for (int c = 0; c < 2; ++c) {
            for (auto& p : players) {
                if (!p.isEliminated) {
                    p.holeCards.push_back(deck.back());
                    deck.pop_back();
                }
            }
        }

        std::cout << "\n=============================================\n";
        std::cout << "     4-PLAYER TEXAS HOLD'EM (MONTE CARLO)    \n";
        std::cout << "=============================================\n";
        std::cout << "Everyone posts $" << ANTE << " ante. Starting Pot: $" << pot << "\n";

        int highestBet = 0;
        std::cout << "\n================ PRE-FLOP ================\n";
        handleBettingRound(pot, highestBet);

        if (countActiveNonFolded() > 1) {
            for (int i = 0; i < 3; ++i) {
                board.push_back(deck.back());
                deck.pop_back();
            }
            std::cout << "\n================ THE FLOP ================\n";
            printCardsVisual(board);
            highestBet = 0;
            handleBettingRound(pot, highestBet);
        }

        if (countActiveNonFolded() > 1) {
            board.push_back(deck.back());
            deck.pop_back();
            std::cout << "\n================ THE TURN ================\n";
            printCardsVisual(board);
            highestBet = 0;
            handleBettingRound(pot, highestBet);
        }

        if (countActiveNonFolded() > 1) {
            board.push_back(deck.back());
            deck.pop_back();
            std::cout << "\n================ THE RIVER ===============\n";
            printCardsVisual(board);
            highestBet = 0;
            handleBettingRound(pot, highestBet);
        }

        if (countActiveNonFolded() == 1) {
            for (auto& p : players) {
                if (!p.isEliminated && !p.folded) {
                    p.chips += pot;
                    std::cout << "\n" << C_GRN << p.name << " wins $" << pot
                              << " (all others folded)!" << C_RST << "\n";
                    break;
                }
            }
            return;
        }

        std::cout << "\n=============================================\n";
        std::cout << "                THE SHOWDOWN                 \n";
        std::cout << "=============================================\n";
        std::cout << "COMPLETE 5-CARD BOARD:\n";
        printCardsVisual(board);

        int bestScore = -1;
        std::vector<int> winners;

        for (size_t i = 0; i < players.size(); ++i) {
            auto& p = players[i];
            if (p.isEliminated) continue;

            std::cout << "\n" << p.name << " cards:\n";
            printCardsVisual(p.holeCards);

            if (p.folded) {
                std::cout << "Status: [Folded]\n";
                continue;
            }

            int cards[7];
            cards[0] = cardToInt(p.holeCards[0]);
            cards[1] = cardToInt(p.holeCards[1]);
            for (int b = 0; b < 5; ++b) cards[2 + b] = cardToInt(board[b]);

            int finalScore = evaluate7Cards(cards);
            std::cout << "Hand: " << scoreToName(finalScore) << "\n";

            if (finalScore > bestScore) {
                bestScore = finalScore;
                winners.clear();
                winners.push_back(static_cast<int>(i));
            } else if (finalScore == bestScore) {
                winners.push_back(static_cast<int>(i));
            }
        }

        int share = pot / static_cast<int>(winners.size());
        int remainder = pot % static_cast<int>(winners.size());
        std::cout << "\n" << C_GRN << "ROUND WINNER(S): ";
        for (size_t i = 0; i < winners.size(); ++i) {
            int wIdx = winners[i];
            int won = share + (i == 0 ? remainder : 0);
            players[wIdx].chips += won;
            std::cout << players[wIdx].name << " (+$" << won << ")";
            if (i + 1 < winners.size()) std::cout << " & ";
        }
        std::cout << C_RST << "\n";
    }
};

int main() {
    HoldemEngine game;
    char playAgain = 'y';

    while (playAgain == 'y' || playAgain == 'Y') {
        game.runHand();

        std::cout << "\n----------------------------------------\n";
        std::cout << "Play another round? (y/n): ";
        std::cin >> playAgain;
        std::cout << "----------------------------------------\n\n";
    }

    std::cout << "Thanks for playing! Exiting game.\n";
    return 0;
}
