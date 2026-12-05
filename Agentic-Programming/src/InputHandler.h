#ifndef BLACKJACK_INPUTHANDLER_H
#define BLACKJACK_INPUTHANDLER_H

#include <istream>
#include <optional>
#include <ostream>
#include <string>

// InputHandler: reads and validates ALL console input (bets, actions, play
// again). Reads whole lines with std::getline (never `>> int`), re-asks on bad
// input, never throws on user input. Every method returns std::nullopt on
// end of input (EOF / stream failure) so callers can quit cleanly instead of
// looping forever.
class InputHandler {
public:
    InputHandler(std::istream& in, std::ostream& out);

    // Asks for a bet in [minBet, maxBet]. Rejects empty lines, non-numbers,
    // trailing junk, negatives and out-of-range values; re-asks.
    std::optional<int> readBet(int minBet, int maxBet);

    // `allowed` is a string of upper-case action letters from "HSDP" that are
    // legal right now; only those are shown. Input is case-insensitive.
    // A known but currently illegal action gets a specific message; re-asks.
    std::optional<char> readAction(const std::string& allowed);

    // true = play again (Y), false = quit (Q). Case-insensitive; re-asks otherwise.
    std::optional<bool> readPlayAgain();

    // Pure parsing helpers (public + static so they can be unit tested without streams).
    static std::string trim(const std::string& s);
    // Returns the integer if `text` (after trimming) is only digits and fits; otherwise nullopt.
    static std::optional<long long> parseWholeNumber(const std::string& text);

private:
    bool readLine(std::string& line);   // false on EOF / failure

    std::istream& in_;
    std::ostream& out_;
};

#endif
