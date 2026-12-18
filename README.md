# Poker AI Engine

A 4-player Texas Hold'em game in C++ that you play in the terminal against three bots. The bots don't use any trained model. Each one runs a Monte Carlo simulation to estimate how often its hand wins, compares that to the pot odds, and decides whether to fold, call or raise.

I built this to learn how poker hand evaluation works and how far plain Monte Carlo sampling gets you without any actual game theory.

## What it does

- Texas Hold'em with a dealer button, small blind ($5) and big blind ($10)
- You (seat 1) against three bots: Alpha, Bravo and Charlie, everyone starting with $1000
- Pre-flop, flop, turn, river and showdown, with card art in the terminal
- Side pots when someone is all-in for less than the others
- A second mode that runs a Monte Carlo convergence experiment and prints how the error shrinks as the number of simulations goes up

## Build and run

You need a C++17 compiler (g++ is what I use) and `make`.

```
make
./poker
```

Pick mode 1 to play, or mode 2 for the convergence experiment.

When it's your turn:

| Key | Action |
|-----|--------|
| `c` | check or call |
| `r` | raise (it asks how much to raise by) |
| `f` | fold |
| `a` | all-in |

If you run out of chips, or fewer than two players are left, the table resets and everybody starts again with $1000.

## How it works

**Hand evaluator** (`HandEvaluator`). Cards are turned into numbers 0-51. For 7 cards it tries all 21 ways of picking 5 and keeps the best one. Each 5-card hand becomes a single integer: the hand category (high card up to straight flush) times 15^5, plus the ranks as base-15 digits in order of importance, so comparing two hands is just comparing two numbers. The A-2-3-4-5 straight is handled as the lowest straight.

**Monte Carlo equity** (`MonteCarloSimulator`). To estimate a bot's chance of winning, it takes the cards it can't see, deals random hands to the opponents still in, finishes the board, and checks who wins. It repeats this 1500 times per decision and averages the results. Ties count as a share of a win. The simulator throws an exception on bad input, like duplicate cards or a board with more than 5 cards.

**Bot decisions** (`PokerEngine::getBotDecision`). The bot compares its equity to the pot odds. It only calls if equity is higher than the price of the call. For raising, it uses an equity threshold that is a bit lower when the bot is on the button or right before it. It raises with a strong hand, sometimes raises with a medium hand, and occasionally bluffs from late position when nobody has bet. A betting round allows at most 3 raises.

**Pots** (`Payout`). Every player's total contribution for the hand is tracked. At showdown the chips are split into a main pot and side pots by contribution level, and each pot goes to the best hand among the players who paid into it. Uncalled bets go back to whoever made them.

## Tests

```
make test
```

This builds and runs `tests/tests.cpp`. It covers:

- every one of the 2,598,960 possible 5-card hands, checking the number of hands in each category against the known counts
- kickers, ties, the wheel straight and category ordering
- bad input to the simulator and the evaluator
- equity checks with a fixed seed (for example, aces against one opponent should win around 85%)
- side pot payouts, including uncalled bets and folded money
- 300 hands of bots playing each other, checking that the total chips on the table never changes

There is also `make sanitize`, which runs the same tests with AddressSanitizer and UndefinedBehaviorSanitizer.

## Project layout


```
include/   headers
src/       implementation and main.cpp
tests/     tests.cpp
Makefile
LICENSE
```

## Limitations

- The bots assume every opponent holds a random hand. They don't track betting patterns, so a big raise doesn't make them think you have something strong.
- There is no minimum raise rule, and no limit on how small a raise can be.
- It isn't a GTO solver or a learning AI. It's a heuristic bot.
- Cards are stored as strings, which is simple but not the fastest option.
- Terminal only, with ANSI colors, so it may look odd on terminals that don't support them.

## Ideas for later

- Weight opponent hands by their betting instead of using random hands
- Use a faster evaluator (lookup tables) and measure simulations per second
- Add minimum raise rules
- Try regret minimization (CFR) for a heads-up version

## License

MIT, see the [LICENSE](LICENSE) file.

Made by Harshit-hub17
