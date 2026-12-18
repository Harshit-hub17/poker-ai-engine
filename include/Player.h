#ifndef PLAYER_H
#define PLAYER_H

#include <string>
#include <vector>

struct Player {
    int id = 0;
    std::string name;
    std::vector<std::string> holeCards;
    int chips = 1000;
    int currentBet = 0;      
    int totalHandBet = 0;    
    bool folded = false;
    bool isAllIn = false;
    bool isEliminated = false;
};

#endif
