#include "Game.h"

#include <algorithm>

namespace {
const char* kRule = "----------------------------------------------------------";

std::string signedChips(int net) {
    if (net > 0) return "+" + std::to_string(net) + " chips";
    if (net < 0) return "-" + std::to_string(-net) + " chips";
    return "+0 chips";
}
}  // namespace

Game::Game(std::istream& in, std::ostream& out, std::optional<unsigned> seed)
    : out_(out), input_(in, out), shoe_(seed), player_(), dealer_() {}

Shoe& Game::shoe() { return shoe_; }
const Player& Game::player() const { return player_; }
const Dealer& Game::dealer() const { return dealer_; }

int Game::totalCardsAccounted() const {
    return shoe_.totalCards() + player_.cardCount() + dealer_.cardCount();
}

// ---------------------------------------------------------------- rules

Outcome Game::evaluate(const Hand& player, const Hand& dealer) {
    if (player.isBust()) return Outcome::Bust;                 // player bust loses even if dealer busts
    const bool pBJ = player.isBlackjack();                     // false for split hands
    const bool dBJ = dealer.isBlackjack();
    if (pBJ && dBJ) return Outcome::Push;
    if (pBJ) return Outcome::Blackjack;
    if (dBJ) return Outcome::Lose;                             // dealer BJ beats any non-BJ, incl. 21
    if (dealer.isBust()) return Outcome::DealerBust;
    if (player.total() > dealer.total()) return Outcome::Win;
    if (player.total() < dealer.total()) return Outcome::Lose;
    return Outcome::Push;
}

int Game::payout(Outcome outcome, int bet) {
    switch (outcome) {
        case Outcome::Blackjack:  return bet + (bet * 3) / 2;   // 3:2, integer division rounds down
        case Outcome::Win:
        case Outcome::DealerBust: return bet * 2;               // 1:1
        case Outcome::Push:       return bet;                   // stake returned
        case Outcome::Lose:
        case Outcome::Bust:       return 0;
    }
    return 0;
}

std::string Game::describe(Outcome outcome) {
    switch (outcome) {
        case Outcome::Blackjack:  return "Blackjack! You win 3:2";
        case Outcome::Win:        return "You win";
        case Outcome::DealerBust: return "Dealer busts - you win";
        case Outcome::Push:       return "Push - bet returned";
        case Outcome::Lose:       return "Dealer wins";
        case Outcome::Bust:       return "Bust - you lose";
    }
    return "";
}

// ---------------------------------------------------------------- flow

int Game::run() {
    out_ << "==========================================================\n"
         << "                      BLACKJACK\n"
         << "  6-deck shoe | Blackjack pays 3:2 | Dealer stands on 17\n"
         << "  Bets " << kMinBet << "-" << kMaxBet << " | You start with "
         << player_.bankroll() << " chips\n"
         << "==========================================================\n";

    while (true) {
        if (player_.bankroll() < kMinBet) {
            out_ << "\nYou have fewer than " << kMinBet << " chips. GAME OVER.\n";
            break;
        }
        if (!playRound()) {
            out_ << "Input ended. Leaving the table.\n";
            break;
        }
        if (player_.bankroll() < kMinBet) {
            out_ << "\nYou have fewer than " << kMinBet << " chips. GAME OVER.\n";
            break;
        }
        std::optional<bool> again = input_.readPlayAgain();
        if (!again || !*again) break;
    }
    out_ << "Final bankroll: " << player_.bankroll() << " chips. Thanks for playing!\n";
    return player_.bankroll();
}

bool Game::playRound() {
    // Guard: with fewer than kMinBet chips no legal bet exists (the prompt would show an
    // impossible range like "10-5"). run() already checks this; the guard protects direct
    // callers such as tests. Returning false means "no further round can be played".
    if (player_.bankroll() < kMinBet) {
        out_ << "You need at least " << kMinBet << " chips to place a bet.\n";
        return false;
    }

    // Between rounds every card is in the shoe, so this is the only place a reshuffle happens.
    if (shoe_.needsReshuffle()) {
        shoe_.reshuffle();
        out_ << "\n*** 75% of the shoe has been dealt - reshuffling all 312 cards ***\n";
    }

    out_ << "\n" << kRule << "\nBankroll: " << player_.bankroll() << " chips\n";
    const int maxBet = std::min(kMaxBet, player_.bankroll());
    std::optional<int> bet = input_.readBet(kMinBet, maxBet);
    if (!bet) return false;               // EOF before any card is dealt: nothing to undo
    if (!player_.placeBet(*bet)) {
        // Unreachable: readBet only returns values in [kMinBet, min(kMaxBet, bankroll)].
        // Kept as a model-level check so a hand is never dealt with a bet of 0.
        out_ << "That bet could not be placed.\n";
        return false;
    }

    // Deal order: player, dealer up, player, dealer hole.
    player_.hit(shoe_);
    dealer_.hit(shoe_);
    player_.hit(shoe_);
    dealer_.hit(shoe_);
    showTable();

    bool inputOpen = true;

    // Rule 1: silent peek. peekForBlackjack() is true only for an A/10-value up card
    // that completes a blackjack; when it is false nothing is printed or revealed.
    if (dealer_.peekForBlackjack()) {
        // Rule 1: reveal and end the round at once. Player BJ pushes, otherwise
        // only the original bet is lost (no double/split happened yet).
        dealer_.revealHole();
        out_ << "Dealer checks the hole card... Dealer has BLACKJACK!\n";
        showTable();
    } else {
        if (player_.hand(0).isBlackjack()) {
            // Rule 6: natural blackjack paid immediately, no player action.
            dealer_.revealHole();
            out_ << "You have BLACKJACK!\n";
            showTable();
        } else {
            inputOpen = playerTurn();
            dealerTurn();
        }
    }

    settle();
    collectCards();
    return inputOpen;
}

bool Game::playerTurn() {
    for (std::size_t i = 0; i < player_.handCount(); ++i) {
        // Hand 1's header is printed right after the split; later hands get theirs here
        // (skipped for split aces, which are already finished).
        if (i > 0 && !player_.hand(i).isFinished()) {
            out_ << "\n-- Playing hand " << (i + 1) << " --\n";
            showTable();
        }

        while (!player_.hand(i).isFinished()) {
            const Hand& h = player_.hand(i);
            if (h.isBust()) {
                out_ << "Bust with " << h.total() << ".\n";
                player_.stand(i);
                break;
            }
            if (h.total() == 21) {
                out_ << "21 - standing automatically.\n";
                player_.stand(i);
                break;
            }

            std::string allowed = "HS";
            if (player_.canDoubleDown(i)) allowed += 'D';
            if (player_.canSplit(i)) allowed += 'P';

            std::optional<char> action = input_.readAction(allowed);
            if (!action) {
                // EOF: stand on every unfinished hand so the round settles fairly, then quit.
                out_ << "End of input - standing on all remaining hands.\n";
                for (std::size_t j = 0; j < player_.handCount(); ++j) player_.stand(j);
                return false;
            }

            switch (*action) {
                case 'H':
                    player_.hit(shoe_, i);
                    break;
                case 'S':
                    player_.stand(i);
                    continue;   // nothing changed on the table, no need to redraw it
                case 'D':
                    player_.doubleDown(shoe_, i);
                    out_ << "Doubled down: bet is now " << player_.hand(i).bet() << ", one card only.\n";
                    break;
                case 'P': {
                    const bool aces = player_.hand(i).card(0).isAce();
                    player_.split(shoe_, i);
                    out_ << "Split into two hands, each with a bet of " << player_.hand(0).bet() << ".\n";
                    if (aces) out_ << "Split aces receive exactly one card each.\n";
                    if (!aces) out_ << "\n-- Playing hand 1 --\n";
                    break;
                }
                default:
                    break;   // unreachable: InputHandler only returns letters from `allowed`
            }
            showTable();
            if (player_.hand(i).isBust() && player_.hand(i).isFinished()) {
                out_ << "Bust with " << player_.hand(i).total() << ".\n";   // busted on a double
            }
        }
    }
    return true;
}

void Game::dealerTurn() {
    dealer_.revealHole();
    out_ << "\nDealer reveals the hole card.\n";
    if (player_.allHandsBust()) {
        out_ << "All your hands busted - dealer does not draw.\n";
        showTable();
        return;
    }
    const int drawn = dealer_.playTurn(shoe_);
    if (drawn > 0) out_ << "Dealer draws " << drawn << (drawn == 1 ? " card.\n" : " cards.\n");
    out_ << "Dealer stands.\n";
    showTable();
}

void Game::settle() {
    out_ << "\nResults:\n";
    int roundNet = 0;
    for (std::size_t i = 0; i < player_.handCount(); ++i) {
        const Hand& h = player_.hand(i);
        const Outcome o = evaluate(h, dealer_.hand());
        const int returned = payout(o, h.bet());
        const int net = returned - h.bet();
        roundNet += net;
        player_.collect(returned);
        out_ << "  ";
        if (player_.handCount() > 1) out_ << "Hand " << (i + 1) << ": ";
        out_ << describe(o) << " (" << signedChips(net) << ")\n";
    }
    if (player_.handCount() > 1) out_ << "  Round total: " << signedChips(roundNet) << "\n";
    out_ << "Bankroll: " << player_.bankroll() << " chips\n";
}

void Game::collectCards() {
    player_.returnCards(shoe_);
    dealer_.returnCards(shoe_);
}

void Game::showTable() const {
    out_ << "\n";
    dealer_.showHand(out_);
    player_.showHand(out_);
}
