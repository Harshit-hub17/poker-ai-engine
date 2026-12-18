#ifndef HAND_EVALUATOR_H
#define HAND_EVALUATOR_H

#include <string>
#include <vector>

class HandEvaluator {
public:
    static constexpr int BASE15_5 = 759375; // 15^5

    static int cardToInt(const std::string& card);
    static int evaluate5Cards(const int c[5]);
    static int evaluate7Cards(const int cards[7]);
    static int evaluate7Strings(const std::vector<std::string>& hole,
                                const std::vector<std::string>& board);
    static std::string scoreToName(int score);
};

#endif
