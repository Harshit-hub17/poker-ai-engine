#include <cassert>
#include <iostream>
#include <vector>
#include "HandEvaluator.h"
#include "MonteCarlo.h"

int main() {
    
    assert(HandEvaluator::cardToInt("2s") == 0);
    assert(HandEvaluator::cardToInt("As") == 48);
    assert(HandEvaluator::cardToInt("Ac") == 51);

    
    int kings = HandEvaluator::evaluate7Strings({"Ks", "Kd"}, {"7h", "8c", "9d", "2s", "4h"});
    int deuces = HandEvaluator::evaluate7Strings({"2h", "2d"}, {"Ah", "Kc", "9d", "5s", "3h"});
    assert(kings > deuces);
    assert(HandEvaluator::scoreToName(kings) == "One Pair");

    
    int wheel = HandEvaluator::evaluate7Strings({"As", "2d"}, {"3h", "4c", "5s", "9d", "Jh"});
    int sixHigh = HandEvaluator::evaluate7Strings({"6s", "2d"}, {"3h", "4c", "5s", "9d", "Jh"});
    assert(HandEvaluator::scoreToName(wheel) == "Straight");
    assert(HandEvaluator::scoreToName(sixHigh) == "Straight");
    assert(sixHigh > wheel);

    
    int doubleTrips = HandEvaluator::evaluate7Strings({"As", "Ad"}, {"Ah", "Ks", "Kd", "Kc", "2h"});
    assert(HandEvaluator::scoreToName(doubleTrips) == "Full House");

    
    int straightFlush = HandEvaluator::evaluate7Strings({"9s", "8s"}, {"7s", "6s", "5s", "Ac", "Kd"});
    int quads = HandEvaluator::evaluate7Strings({"As", "Ad"}, {"Ah", "Ac", "Ks", "Qd", "2h"});
    assert(HandEvaluator::scoreToName(straightFlush) == "Straight Flush");
    assert(HandEvaluator::scoreToName(quads) == "Four of a Kind");
    assert(straightFlush > quads);

    
    MonteCarloSimulator mc(42);

    
    double nutsEq = mc.estimateEquity({"As", "Ks"}, {"Qs", "Js", "Ts", "2d", "3c"}, 3, 1000);
    assert(nutsEq == 1.0);

    
    double aa1 = mc.estimateEquity({"As", "Ah"}, {}, 1, 5000);
    assert(aa1 > 0.80 && aa1 < 0.90);

    
    double aa3 = mc.estimateEquity({"As", "Ah"}, {}, 3, 5000);
    assert(aa3 > 0.57 && aa3 < 0.71);
    assert(aa3 < aa1);

    
    double sevenTwo = mc.estimateEquity({"7s", "2d"}, {}, 1, 5000);
    assert(sevenTwo > 0.30 && sevenTwo < 0.41);

    std::cout << "All unit tests passed successfully!\n";
    return 0;
}
