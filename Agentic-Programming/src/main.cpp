#include <exception>
#include <iostream>
#include <optional>
#include <string>

#include "Game.h"

// Usage: blackjack [seed]
// An optional unsigned integer seed makes the shuffle reproducible.
int main(int argc, char* argv[]) {
    std::optional<unsigned> seed;
    if (argc > 1) {
        try {
            seed = static_cast<unsigned>(std::stoul(argv[1]));
        } catch (const std::exception&) {
            std::cerr << "Ignoring invalid seed '" << argv[1] << "', using a random shuffle.\n";
        }
    }

    try {
        Game game(std::cin, std::cout, seed);
        game.run();
    } catch (const std::exception& e) {
        // Should be unreachable; guarantees a clean message instead of a crash.
        std::cerr << "Internal error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
