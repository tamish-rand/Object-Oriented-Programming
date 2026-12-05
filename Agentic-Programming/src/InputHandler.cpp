#include "InputHandler.h"

#include <cctype>

namespace {
// Long enough for any legal bet; anything longer is certainly out of range,
// and capping it means std::stoll can never overflow.
constexpr std::size_t kMaxDigits = 9;

std::string actionLabel(char a) {
    switch (a) {
        case 'H': return "[H]it";
        case 'S': return "[S]tand";
        case 'D': return "[D]ouble";
        case 'P': return "s[P]lit";
        default:  return "";
    }
}
}  // namespace

InputHandler::InputHandler(std::istream& in, std::ostream& out) : in_(in), out_(out) {}

bool InputHandler::readLine(std::string& line) {
    if (!std::getline(in_, line)) return false;
    return true;
}

std::string InputHandler::trim(const std::string& s) {
    std::size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

std::optional<long long> InputHandler::parseWholeNumber(const std::string& text) {
    const std::string t = trim(text);
    if (t.empty() || t.size() > kMaxDigits) return std::nullopt;
    for (char c : t) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return std::nullopt;
    }
    return std::stoll(t);
}

std::optional<int> InputHandler::readBet(int minBet, int maxBet) {
    while (true) {
        out_ << "Place your bet (" << minBet << "-" << maxBet << "): " << std::flush;
        std::string line;
        if (!readLine(line)) { out_ << "\n"; return std::nullopt; }

        const std::string t = trim(line);
        if (t.empty()) {
            out_ << "  Please enter a bet amount.\n";
            continue;
        }
        // Letters, signs, decimals or trailing junk ("50abc", "-5", "1.5", "5 0") -> not a number.
        bool allDigits = true;
        for (char c : t) if (!std::isdigit(static_cast<unsigned char>(c))) { allDigits = false; break; }
        if (!allDigits) {
            out_ << "  '" << t << "' is not a valid whole number. Please enter digits only.\n";
            continue;
        }
        // parseWholeNumber returns nullopt for digit strings too long to be a legal
        // bet (avoids overflow), which is reported as out of range.
        std::optional<long long> value = parseWholeNumber(t);
        if (!value || *value < minBet || *value > maxBet) {
            out_ << "  Bet must be between " << minBet << " and " << maxBet << ".\n";
            continue;
        }
        return static_cast<int>(*value);
    }
}

std::optional<char> InputHandler::readAction(const std::string& allowed) {
    std::string prompt;
    for (char a : allowed) {
        if (!prompt.empty()) prompt += "  ";
        prompt += actionLabel(a);
    }
    while (true) {
        out_ << "Your move: " << prompt << " > " << std::flush;
        std::string line;
        if (!readLine(line)) { out_ << "\n"; return std::nullopt; }

        const std::string t = trim(line);
        if (t.size() != 1) {
            out_ << "  Please enter one letter: " << allowed << ".\n";
            continue;
        }
        const char c = static_cast<char>(std::toupper(static_cast<unsigned char>(t[0])));
        if (allowed.find(c) != std::string::npos) return c;

        if (c == 'D') {
            out_ << "  You can't double down right now (only on your first two cards, with enough chips).\n";
        } else if (c == 'P') {
            out_ << "  You can't split right now (needs a pair of the same rank, once per round, with enough chips).\n";
        } else {
            out_ << "  '" << t << "' is not a valid move. Choose from: " << allowed << ".\n";
        }
    }
}

std::optional<bool> InputHandler::readPlayAgain() {
    while (true) {
        out_ << "Play another round? [Y]es / [Q]uit: " << std::flush;
        std::string line;
        if (!readLine(line)) { out_ << "\n"; return std::nullopt; }

        const std::string t = trim(line);
        if (t.size() == 1) {
            const char c = static_cast<char>(std::toupper(static_cast<unsigned char>(t[0])));
            if (c == 'Y') return true;
            if (c == 'Q') return false;
        }
        out_ << "  Please enter Y to play again or Q to quit.\n";
    }
}
