#ifndef PAYOUT_H
#define PAYOUT_H

#include <vector>

struct PotResult {
    int amount = 0;
    std::vector<int> winners;   
};

struct PayoutSummary {
    std::vector<int> payout;    
    std::vector<PotResult> pots;
};

PayoutSummary resolvePots(const std::vector<int>& contributed,
                          const std::vector<bool>& inHand,
                          const std::vector<int>& score);

#endif
