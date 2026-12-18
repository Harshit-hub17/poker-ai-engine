#include "PokerEngine.h"
#include "HandEvaluator.h"
#include "Payout.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
    const std::string C_RED = "\033[1;31m";
    const std::string C_WHT = "\033[1;37m";
    const std::string C_GRN = "\033[1;32m";
    const std::string C_RST = "\033[0m";

    int readPositiveInt(const std::string& prompt) {
        int value = 0;
        std::cout << prompt;
        while (!(std::cin >> value) || value <= 0) {
            if (std::cin.eof()) throw std::runtime_error("input closed");
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Enter a positive integer: ";
        }
        return value;
    }
}

PokerEngine::PokerEngine(unsigned int seed, bool human)
    : rng(seed), mc(seed + 1), humanPlays(human) {
    initPlayers();
}

void PokerEngine::initPlayers() {
    players.clear();
    std::vector<std::string> names = {"You (Player 1)", "Alpha", "Bravo", "Charlie"};
    if (!humanPlays) names[0] = "Delta";
    for (int i = 0; i < 4; ++i) {
        Player p;
        p.id = i;
        p.name = names[i];
        p.chips = 1000;
        players.push_back(p);
    }

    dealer = static_cast<int>(players.size()) - 1;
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

void PokerEngine::printStacks() const {
    std::cout << "\nChips: ";
    bool first = true;
    for (const auto& p : players) {
        if (p.isEliminated) continue;
        if (!first) std::cout << " | ";
        std::cout << p.name << " $" << p.chips;
        first = false;
    }
    std::cout << "\n";
}

int PokerEngine::countAlive() const {
    int cnt = 0;
    for (const auto& p : players) {
        if (!p.isEliminated) cnt++;
    }
    return cnt;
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

int PokerEngine::totalChips() const {
    int total = 0;
    for (const auto& p : players) total += p.chips;
    return total;
}

int PokerEngine::nextSeat(int from) const {
    const int n = static_cast<int>(players.size());
    for (int step = 1; step <= n; ++step) {
        int seat = (from + step) % n;
        if (!players[seat].isEliminated) return seat;
    }
    return from;
}

bool PokerEngine::isLatePosition(int seat) const {
    const int n = static_cast<int>(players.size());
    int fromButton = (seat - dealer + n) % n;

    return fromButton == 0 || fromButton == n - 1;
}

int PokerEngine::commitChips(Player& p, int amount, int& pot) {
    amount = std::min(amount, p.chips);
    p.chips -= amount;
    p.currentBet += amount;
    p.totalHandBet += amount;
    pot += amount;
    if (p.chips == 0) p.isAllIn = true;
    return amount;
}

void PokerEngine::postBlind(Player& p, int amount, int& pot, const std::string& label) {
    int paid = commitChips(p, amount, pot);
    std::cout << p.name << " posts the " << label << " ($" << paid << ")"
              << (p.isAllIn ? " (ALL-IN!)" : "") << "\n";
}

void PokerEngine::verifyChips(int expected) const {
    if (totalChips() != expected) {
        throw std::logic_error("chip total changed during the hand");
    }
}

std::string PokerEngine::getBotDecision(const std::vector<std::string>& holeCards,
                                        int activeOpponents,
                                        int currentPot,
                                        int callAmount,
                                        int botChips,
                                        bool isLatePosition,
                                        bool canRaise) {
    double equity = mc.estimateEquity(holeCards, board, activeOpponents, botSims);
    double potOdds = (callAmount == 0) ? 0.0 : (static_cast<double>(callAmount) / (currentPot + callAmount));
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
    // only call when the price is right, equity has to beat the pot odds
    if (equity > potOdds) return "CALL";
    return "FOLD";
}

void PokerEngine::handleBettingRound(int& pot, int& highestBet, int firstToAct) {
    std::vector<bool> acted(players.size(), false);
    int raisesThisRound = 0;
    const int MAX_RAISES = 3;
    size_t idx = static_cast<size_t>(firstToAct);

    auto needsAction = [&](size_t i) {
        const Player& q = players[i];
        if (q.isEliminated || q.folded || q.isAllIn || q.chips <= 0) return false;
        if (q.currentBet < highestBet) return true;
        return !acted[i] && countAbleToBet() > 1;
    };

    auto afterBet = [&](size_t i) {
        if (players[i].currentBet > highestBet) {
            highestBet = players[i].currentBet;
            raisesThisRound++;
            for (size_t j = 0; j < players.size(); ++j) {
                if (j != i) acted[j] = false;
            }
        }
    };

    while (countActiveNonFolded() > 1) {
        bool anyoneLeft = false;
        for (size_t i = 0; i < players.size(); ++i) {
            if (needsAction(i)) {
                anyoneLeft = true;
                break;
            }
        }
        if (!anyoneLeft) break;

        if (needsAction(idx)) {
            Player& p = players[idx];
            int amountToCall = highestBet - p.currentBet;
            acted[idx] = true;

            if (humanPlays && p.id == 0) {
                std::cout << "\n----------------------------------------\n";
                std::cout << "YOUR POCKET HAND:\n";
                printCardsVisual(p.holeCards);
                std::cout << "Pot: $" << pot << " | To Call: $" << std::min(amountToCall, p.chips)
                          << " | Your Chips: $" << p.chips << "\n";

                char choice = 0;
                while (true) {
                    std::cout << "Choose -> (c)heck/call, (r)aise, (f)old, (a)ll-in: ";
                    if (!(std::cin >> choice)) throw std::runtime_error("input closed");
                    choice = static_cast<char>(std::tolower(static_cast<unsigned char>(choice)));
                    if (choice == 'r' && p.chips <= amountToCall) {
                        std::cout << "Not enough chips to raise, call or go all-in instead.\n";
                        continue;
                    }
                    if (choice == 'c' || choice == 'r' || choice == 'f' || choice == 'a') break;
                    std::cout << "Unknown option.\n";
                }

                if (choice == 'f') {
                    p.folded = true;
                    std::cout << "You folded.\n";
                } else if (choice == 'r') {
                    int maxExtra = p.chips - amountToCall;
                    int raiseBy = readPositiveInt("Enter amount to raise BY (max $" + std::to_string(maxExtra) + "): ");
                    if (raiseBy > maxExtra) raiseBy = maxExtra;

                    commitChips(p, amountToCall + raiseBy, pot);
                    afterBet(idx);
                    std::cout << "You raise by $" << raiseBy << (p.isAllIn ? " (ALL-IN!)" : "") << "\n";
                } else if (choice == 'a') {
                    int allInAmt = commitChips(p, p.chips, pot);
                    afterBet(idx);
                    std::cout << "You shoved ALL-IN for $" << allInAmt << "!\n";
                } else {
                    int actualCall = commitChips(p, amountToCall, pot);
                    if (actualCall == 0) std::cout << "You check.\n";
                    else std::cout << "You call $" << actualCall << (p.isAllIn ? " (ALL-IN!)" : "") << ".\n";
                }
            } else {
                int activeOpponents = countActiveNonFolded() - 1;
                bool canRaise = (raisesThisRound < MAX_RAISES) && (countAbleToBet() > 1);

                std::string decision = getBotDecision(
                    p.holeCards, activeOpponents, pot,
                    std::min(amountToCall, p.chips), p.chips,
                    isLatePosition(static_cast<int>(idx)), canRaise
                );

                if (decision == "FOLD") {
                    p.folded = true;
                    std::cout << p.name << " folds.\n";
                } else if (decision == "CHECK") {
                    std::cout << p.name << " checks.\n";
                } else if (decision == "CALL") {
                    int actualCall = commitChips(p, amountToCall, pot);
                    std::cout << p.name << " calls $" << actualCall << (p.isAllIn ? " (ALL-IN!)" : "") << ".\n";
                } else if (decision.rfind("RAISE ", 0) == 0) {
                    int raiseBy = std::stoi(decision.substr(6));
                    int paid = commitChips(p, amountToCall + raiseBy, pot);
                    int realRaise = paid - amountToCall;
                    if (realRaise <= 0) {
                        std::cout << p.name << " calls $" << paid << (p.isAllIn ? " (ALL-IN!)" : "") << ".\n";
                    } else {
                        afterBet(idx);
                        std::cout << p.name << " raises by $" << realRaise << (p.isAllIn ? " (ALL-IN!)" : "") << "!\n";
                    }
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
    for (auto& p : players) {
        if (p.chips <= 0) p.isEliminated = true;
    }
    if (players[0].isEliminated || countAlive() < 2) {
        std::cout << "\n[Table Reset: All players start fresh with $1000 chips!]\n";
        initPlayers();
    }

    const int chipsBefore = totalChips();

    board.clear();
    for (auto& p : players) {
        p.holeCards.clear();
        p.folded = false;
        p.isAllIn = false;
        p.currentBet = 0;
        p.totalHandBet = 0;
    }

    dealer = nextSeat(dealer);
    buildDeck();
    std::shuffle(deck.begin(), deck.end(), rng);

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
    std::cout << "Dealer: " << players[dealer].name
              << " | Blinds: $" << SMALL_BLIND << "/$" << BIG_BLIND << "\n";

    int pot = 0;
    int sbSeat = (countAlive() == 2) ? dealer : nextSeat(dealer);
    int bbSeat = nextSeat(sbSeat);
    postBlind(players[sbSeat], SMALL_BLIND, pot, "small blind");
    postBlind(players[bbSeat], BIG_BLIND, pot, "big blind");

    int highestBet = 0;
    for (const auto& p : players) highestBet = std::max(highestBet, p.currentBet);

    std::cout << "\n================ PRE-FLOP ================\n";
    handleBettingRound(pot, highestBet, nextSeat(bbSeat));

    struct Street { int cards; const char* title; };
    const Street streets[] = {{3, "THE FLOP"}, {1, "THE TURN"}, {1, "THE RIVER"}};
    for (const auto& street : streets) {
        if (countActiveNonFolded() <= 1) break;
        for (int i = 0; i < street.cards; ++i) {
            board.push_back(deck.back());
            deck.pop_back();
        }
        std::cout << "\n================ " << street.title << " ================\n";
        printCardsVisual(board);
        highestBet = 0;
        handleBettingRound(pot, highestBet, nextSeat(dealer));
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
        printStacks();
        verifyChips(chipsBefore);
        return;
    }

    std::cout << "\n=============================================\n";
    std::cout << "                THE SHOWDOWN                 \n";
    std::cout << "=============================================\n";
    std::cout << "COMPLETE 5-CARD BOARD:\n";
    printCardsVisual(board);

    const size_t n = players.size();
    std::vector<int> contributed(n, 0);
    std::vector<int> score(n, -1);
    std::vector<bool> inHand(n, false);

    for (size_t i = 0; i < n; ++i) {
        const auto& p = players[i];
        contributed[i] = p.totalHandBet;
        if (p.isEliminated || p.folded) continue;

        inHand[i] = true;
        score[i] = HandEvaluator::evaluate7Strings(p.holeCards, board);

        std::cout << "\n" << p.name << " cards:\n";
        printCardsVisual(p.holeCards);
        std::cout << "Hand: " << HandEvaluator::scoreToName(score[i]) << "\n";
    }

    PayoutSummary result = resolvePots(contributed, inHand, score);
    for (size_t i = 0; i < n; ++i) {
        players[i].chips += result.payout[i];
    }

    std::cout << "\n" << C_GRN;
    int shown = 0;
    for (const auto& pr : result.pots) {
        if (pr.winners.empty()) {
            std::cout << "Uncalled bet of $" << pr.amount << " returned\n";
            continue;
        }
        std::string label = (shown == 0) ? "Main pot" : "Side pot " + std::to_string(shown);
        shown++;
        std::cout << label << " $" << pr.amount << " -> ";
        for (size_t w = 0; w < pr.winners.size(); ++w) {
            std::cout << players[pr.winners[w]].name;
            if (w + 1 < pr.winners.size()) std::cout << " & ";
        }
        std::cout << "\n";
    }
    std::cout << C_RST;

    printStacks();
    verifyChips(chipsBefore);
}

void PokerEngine::runConvergenceBenchmark() {
    mc.runConvergenceExperiment({"As", "Ks"}, {}, 1);
    mc.runConvergenceExperiment({"As", "Ks"}, {"Qs", "Js", "2d"}, 3);
}
