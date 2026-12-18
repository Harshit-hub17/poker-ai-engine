#include "HandEvaluator.h"
#include <algorithm>
#include <stdexcept>

int HandEvaluator::cardToInt(const std::string& card) {
    if (card.size() != 2) {
        throw std::invalid_argument("Invalid card string: " + card);
    }
    int r = 0;
    char rc = card[0];
    if (rc >= '2' && rc <= '9') r = rc - '2';
    else if (rc == 'T') r = 8;
    else if (rc == 'J') r = 9;
    else if (rc == 'Q') r = 10;
    else if (rc == 'K') r = 11;
    else if (rc == 'A') r = 12;
    else throw std::invalid_argument("Invalid card rank: " + card);

    int s = 0;
    char sc = card[1];
    if (sc == 's') s = 0;
    else if (sc == 'h') s = 1;
    else if (sc == 'd') s = 2;
    else if (sc == 'c') s = 3;
    else throw std::invalid_argument("Invalid card suit: " + card);

    return r * 4 + s;
}

int HandEvaluator::evaluate5Cards(const int c[5]) {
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
            straightHigh = 3; // 5-high wheel straight (A-2-3-4-5)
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

int HandEvaluator::evaluate7Cards(const int cards[7]) {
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

int HandEvaluator::evaluate7Strings(const std::vector<std::string>& hole,
                                    const std::vector<std::string>& board) {
    if (hole.size() != 2 || board.size() != 5) {
        throw std::invalid_argument("evaluate7Strings needs 2 hole cards and a 5 card board");
    }
    int cards[7];
    cards[0] = cardToInt(hole[0]);
    cards[1] = cardToInt(hole[1]);
    for (int i = 0; i < 5; ++i) {
        cards[2 + i] = cardToInt(board[i]);
    }
    return evaluate7Cards(cards);
}

std::string HandEvaluator::scoreToName(int score) {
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
