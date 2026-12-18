#include "PokerEngine.h"
#include "HandEvaluator.h"
#include <algorithm>
#include <iostream>
#include <limits>

namespace {
    const std::string C_RED = "\033[1;31m";
    const std::string C_WHT = "\033[1;37m";
    const std::string C_GRN = "\033[1;32m";
    const std::string C_RST = "\033[0m";
}

PokerEngine::PokerEngine() : rng(std::random_device{}()) {
    initPlayers();
}

void PokerEngine::initPlayers() {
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

void PokerEngine::buildDeck() {
    deck.clear();
    for (const auto& r : ranks) {
        for (const auto& s : suits) {
            deck.push_back(r + s);
        }
    }
}

std::string PokerEngine::getSuitSymbol(char s) const {
    if (s == 's') return "♠";
    if (s == 'h') return "♥";
    if (s == 'd') return "♦";
    return "♣";
}

void PokerEngine::printCardsVisual(const std::vector<std::string>& cardList) const {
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

int PokerEngine::countActiveNonFolded() const {
    int cnt = 0;
    for (const auto& p : players) {
        if (!p.isEliminated && !p.folded) cnt++;
    }
    return cnt;
}

int PokerEngine::countAbleToBet() const {
    int cnt = 0;
    for (const auto& p : players) {
        if (!p.isEliminated && !p.folded && !p.isAllIn && p.chips > 0) cnt++;
    }
    return cnt;
}

std::string PokerEngine::getBotDecision(const std::vector<std::string>& holeCards,
                                        int activeOpponents,
                                        int currentPot,
                                        int callAmount,
                                        int botChips,
                                        bool isLatePosition,
                                        bool canRaise) {
    double equity = mc.estimateEquity(holeCards, board, activeOpponents, 1500);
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

void PokerEngine::handleBettingRound(int& pot, int& highestBet) {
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
                    std::cout << "Enter amount to raise BY (max $" << (p.chips - amountToCall) << "): ";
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
                    p.holeCards, activeOpponents, pot,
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

void PokerEngine::runHand() {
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

        int finalScore = HandEvaluator::evaluate7Strings(p.holeCards, board);
        std::cout << "Hand: " << HandEvaluator::scoreToName(finalScore) << "\n";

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

void PokerEngine::runConvergenceBenchmark() {
    mc.runConvergenceExperiment({"As", "Ks"}, {}, 1);
    mc.runConvergenceExperiment({"As", "Ks"}, {"Qs", "Js", "2d"}, 3);
}
