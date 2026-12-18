#include <iostream>
#include <numeric>
#include <sstream>
#include <string>
#include <vector>
#include "HandEvaluator.h"
#include "MonteCarlo.h"
#include "Payout.h"
#include "PokerEngine.h"

static int failures = 0;

#define CHECK(cond) \
    do { if (!(cond)) { std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " #cond "\n"; ++failures; } } while (0)

#define CHECK_THROWS(expr) \
    do { bool threw = false; try { (void)(expr); } catch (const std::exception&) { threw = true; } \
         if (!threw) { std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  expected throw: " #expr "\n"; ++failures; } } while (0)

using Cards = std::vector<std::string>;

static int score(const Cards& hole, const Cards& board) {
    return HandEvaluator::evaluate7Strings(hole, board);
}

static std::string name(const Cards& hole, const Cards& board) {
    return HandEvaluator::scoreToName(score(hole, board));
}

static void testCardParsing() {
    CHECK(HandEvaluator::cardToInt("2s") == 0);
    CHECK(HandEvaluator::cardToInt("As") == 48);
    CHECK(HandEvaluator::cardToInt("Ac") == 51);
    CHECK_THROWS(HandEvaluator::cardToInt("1s"));
    CHECK_THROWS(HandEvaluator::cardToInt("Ax"));
    CHECK_THROWS(HandEvaluator::cardToInt("A"));
    CHECK_THROWS(HandEvaluator::cardToInt("Asx"));
}

static void testFiveCardCounts() {
    long counts[9] = {0};
    int c[5];
    for (c[0] = 0; c[0] < 52; ++c[0])
    for (c[1] = c[0] + 1; c[1] < 52; ++c[1])
    for (c[2] = c[1] + 1; c[2] < 52; ++c[2])
    for (c[3] = c[2] + 1; c[3] < 52; ++c[3])
    for (c[4] = c[3] + 1; c[4] < 52; ++c[4]) {
        int cat = HandEvaluator::evaluate5Cards(c) / HandEvaluator::BASE15_5;
        counts[cat]++;
    }

    const long expected[9] = {1302540, 1098240, 123552, 54912, 10200, 5108, 3744, 624, 40};
    long total = 0;
    for (int i = 0; i < 9; ++i) {
        CHECK(counts[i] == expected[i]);
        total += counts[i];
    }
    CHECK(total == 2598960);
}

static void testHandRanking() {
    Cards board = {"7h", "8c", "9d", "2s", "4h"};
    CHECK(score({"Ks", "Kd"}, board) > score({"2h", "2d"}, {"Ah", "Kc", "9d", "5s", "3h"}));
    CHECK(name({"Ks", "Kd"}, board) == "One Pair");

    Cards wb = {"3h", "4c", "5s", "9d", "Jh"};
    CHECK(name({"As", "2d"}, wb) == "Straight");
    CHECK(name({"6s", "2d"}, wb) == "Straight");
    CHECK(score({"6s", "2d"}, wb) > score({"As", "2d"}, wb));

    Cards bb = {"Kh", "Qc", "Js", "9d", "2h"};
    CHECK(score({"As", "Td"}, bb) > score({"6s", "5d"}, {"3h", "4c", "2s", "9d", "Jh"}));

    CHECK(name({"As", "Ad"}, {"Ah", "Ks", "Kd", "Kc", "2h"}) == "Full House");

    Cards sfBoard = {"7s", "6s", "5s", "Ac", "Kd"};
    CHECK(name({"9s", "8s"}, sfBoard) == "Straight Flush");
    CHECK(name({"As", "Ad"}, {"Ah", "Ac", "Ks", "Qd", "2h"}) == "Four of a Kind");
    CHECK(score({"9s", "8s"}, sfBoard) > score({"As", "Ad"}, {"Ah", "Ac", "Ks", "Qd", "2h"}));

    CHECK(name({"As", "2s"}, {"3s", "4s", "5s", "Kd", "Kh"}) == "Straight Flush");
    CHECK(score({"6s", "2s"}, {"3s", "4s", "5s", "Kd", "Kh"}) > score({"As", "2s"}, {"3s", "4s", "5s", "Kd", "Kh"}));
}

static void testKickersAndTies() {

    Cards b1 = {"Kc", "7h", "4c", "3d", "2s"};
    CHECK(score({"Ks", "Ad"}, b1) > score({"Kd", "Qh"}, b1));


    Cards b2 = {"Ks", "Kd", "7h", "7c", "2s"};
    CHECK(score({"Ah", "3d"}, b2) > score({"Qh", "3d"}, b2));


    Cards royal = {"As", "Ks", "Qs", "Js", "Ts"};
    CHECK(score({"2d", "3d"}, royal) == score({"4h", "5h"}, royal));

    Cards fb = {"Ks", "9s", "6s", "3d", "Jh"};
    CHECK(name({"As", "2s"}, fb) == "Flush");
    CHECK(name({"Qs", "7s"}, fb) == "Flush");
    CHECK(score({"As", "2s"}, fb) > score({"Qs", "7s"}, fb));

    Cards qb = {"9s", "9h", "9d", "9c", "2h"};
    CHECK(score({"Ac", "3d"}, qb) > score({"Kc", "3d"}, qb));

    CHECK(score({"5s", "5d"}, {"5h", "Kc", "8d", "2s", "3h"}) < score({"4s", "6d"}, {"5h", "7c", "8d", "2s", "Kh"}));
    CHECK(name({"4s", "6d"}, {"5h", "7c", "8d", "2s", "Kh"}) == "Straight");
}

static void testInputValidation() {
    MonteCarloSimulator mc(1);
    CHECK_THROWS(mc.estimateEquity({"As"}, {}, 1, 100));
    CHECK_THROWS(mc.estimateEquity({"As", "Ks"}, {"Qs", "Js", "Ts", "2d", "3c", "4h"}, 1, 100));
    CHECK_THROWS(mc.estimateEquity({"As", "As"}, {}, 1, 100));
    CHECK_THROWS(mc.estimateEquity({"As", "Ks"}, {"As", "2d", "3c"}, 1, 100));
    CHECK_THROWS(mc.estimateEquity({"As", "Ks"}, {}, 1, 0));
    CHECK_THROWS(mc.estimateEquity({"As", "Ks"}, {}, 30, 100));
    CHECK_THROWS(mc.estimateEquity({"Zs", "Ks"}, {}, 1, 100));
    CHECK_THROWS(HandEvaluator::evaluate7Strings({"As", "Ks"}, {"Qs", "Js"}));
}

static void testEquity() {
    MonteCarloSimulator mc(42);
    
    double nutsEq = mc.estimateEquity({"As", "Ks"}, {"Qs", "Js", "Ts", "2d", "3c"}, 3, 1000);
    CHECK(nutsEq == 1.0);

    CHECK(mc.estimateEquity({"As", "Ks"}, {}, 0, 100) == 1.0);

    double aa1 = mc.estimateEquity({"As", "Ah"}, {}, 1, 5000);
    CHECK(aa1 > 0.80 && aa1 < 0.90);

    double aa3 = mc.estimateEquity({"As", "Ah"}, {}, 3, 5000);
    CHECK(aa3 > 0.57 && aa3 < 0.71);
    CHECK(aa3 < aa1);

    double sevenTwo = mc.estimateEquity({"7s", "2d"}, {}, 1, 5000);
    CHECK(sevenTwo > 0.30 && sevenTwo < 0.41);

    MonteCarloSimulator a(7), b(7);
    CHECK(a.estimateEquity({"Qs", "Qd"}, {}, 2, 2000) == b.estimateEquity({"Qs", "Qd"}, {}, 2, 2000));
}

static int sum(const std::vector<int>& v) {
    return std::accumulate(v.begin(), v.end(), 0);
}

static void testPayouts() {

    {
        auto r = resolvePots({100, 100, 100, 100}, {true, true, true, true}, {5, 9, 3, 9});
        CHECK(r.payout == (std::vector<int>{0, 200, 0, 200}));
        CHECK(r.pots.size() == 1);
    }

    {
        auto r = resolvePots({50, 200, 200, 0}, {true, true, true, false}, {9, 5, 3, -1});
        CHECK(r.payout == (std::vector<int>{150, 300, 0, 0}));
        CHECK(r.pots.size() == 2);
    }

    {
        auto r = resolvePots({100, 100, 40, 40}, {true, true, false, false}, {3, 7, -1, -1});
        CHECK(r.payout == (std::vector<int>{0, 280, 0, 0}));
    }
 
    {
        auto r = resolvePots({500, 100, 100, 0}, {true, true, true, false}, {1, 5, 5, -1});
        CHECK(r.payout == (std::vector<int>{400, 150, 150, 0}));
    }
 
    {
        auto r = resolvePots({100, 100, 300}, {true, true, false}, {5, 5, -1});
        CHECK(r.payout == (std::vector<int>{150, 150, 200}));
    }

    {
        std::vector<int> contrib = {10, 10, 10, 1};
        auto r = resolvePots(contrib, {true, true, true, false}, {1, 1, 1, -1});
        CHECK(r.payout == (std::vector<int>{11, 10, 10, 0}));
        CHECK(sum(r.payout) == sum(contrib));
    }

    {
        std::vector<int> contrib = {100, 300, 600, 600};
        auto r = resolvePots(contrib, {true, true, true, true}, {9, 8, 7, 1});
        CHECK(r.payout == (std::vector<int>{400, 600, 600, 0}));
        CHECK(sum(r.payout) == sum(contrib));
    }
    CHECK_THROWS(resolvePots({1, 2}, {true}, {1, 2}));
}

static void testEngineChipConservation() {
    PokerEngine engine(1234, false);
    engine.setBotSimulations(60);

    std::ostringstream sink;
    std::streambuf* old = std::cout.rdbuf(sink.rdbuf());
    bool ok = true;
    try {
        for (int i = 0; i < 300; ++i) {
            engine.runHand();
            if (engine.chipsOnTable() != 4000) ok = false;
        }
    } catch (const std::exception& e) {
        ok = false;
        std::cout.rdbuf(old);
        std::cerr << "engine threw: " << e.what() << "\n";
    }
    std::cout.rdbuf(old);
    CHECK(ok);
}

int main() {
    testCardParsing();
    testFiveCardCounts();
    testHandRanking();
    testKickersAndTies();
    testInputValidation();
    testEquity();
    testPayouts();
    testEngineChipConservation();

    if (failures == 0) {
        std::cout << "All unit tests passed.\n";
        return 0;
    }
    std::cout << failures << " check(s) failed.\n";
    return 1;
}
