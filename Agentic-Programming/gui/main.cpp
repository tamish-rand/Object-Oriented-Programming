#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>

#include "GuiGame.h"

// Usage: blackjack_gui [--autoplay N] [--seed S | S]
//   --autoplay N   play N rounds automatically with random legal actions, checking
//                  invariants every frame; exit 0 on success, 1 on any failure.
//   --seed S / S   unsigned seed for a reproducible shuffle (and autoplay choices).
namespace {
bool parseUnsigned(const std::string& s, unsigned long& out) {
    if (s.empty() || s.size() > 9) return false;
    for (char c : s) if (c < '0' || c > '9') return false;
    out = std::stoul(s);
    return true;
}

int usage() {
    std::cerr << "Usage: blackjack_gui [--autoplay N] [--seed S | S]\n";
    return 2;
}
}  // namespace

int main(int argc, char* argv[]) {
    GuiGame::Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        unsigned long value = 0;
        if (arg == "--autoplay") {
            if (i + 1 >= argc || !parseUnsigned(argv[i + 1], value) || value == 0) return usage();
            options.autoplayRounds = static_cast<int>(value);
            ++i;
        } else if (arg == "--seed") {
            if (i + 1 >= argc || !parseUnsigned(argv[i + 1], value)) return usage();
            options.seed = static_cast<unsigned>(value);
            ++i;
        } else if (parseUnsigned(arg, value)) {
            options.seed = static_cast<unsigned>(value);
        } else {
            return usage();
        }
    }

    try {
        GuiGame game(options);
        return game.run();
    } catch (const std::exception& e) {
        std::cerr << "Internal error: " << e.what() << "\n";
        return 1;
    }
}
