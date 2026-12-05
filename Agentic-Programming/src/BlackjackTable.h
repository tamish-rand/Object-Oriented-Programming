#ifndef BLACKJACK_BLACKJACKTABLE_H
#define BLACKJACK_BLACKJACKTABLE_H

#include <cstddef>
#include <optional>
#include <vector>

#include "Dealer.h"
#include "Player.h"
#include "Rules.h"
#include "Shoe.h"

// BlackjackTable: UI-independent round state machine for the GUI.
//
//   Betting -> PlayerTurn -> DealerTurn -> RoundOver -> (Betting | GameOver)
//   (Betting can also go straight to RoundOver on a dealer-peek blackjack or a
//    player natural, exactly like the console flow.)
//
// No raylib, no I/O, so it is unit-testable. It owns the Shoe, Player and Dealer
// and REUSES their rules (Hand totals, Player::canDoubleDown/canSplit, Dealer
// peek/draw rule, Rules::evaluate/payout); it only decides *when* each happens.
// Every action returns whether it was legal; an illegal action changes nothing.
class BlackjackTable {
public:
    enum class State { Betting, PlayerTurn, DealerTurn, RoundOver, GameOver };

    struct HandResult {
        Outcome outcome;
        int bet;   // final bet on the hand (doubled bets included)
        int net;   // chips won (+) or lost (-)
    };

    explicit BlackjackTable(std::optional<unsigned> seed = std::nullopt,
                            int startingBankroll = Player::kStartingBankroll);

    State state() const;

    // ---- Betting (pending bet built from chip clicks, then deal) ----
    int pendingBet() const;
    int maxBet() const;                 // min(Rules::kMaxBet, bankroll)
    bool canAddChips(int chips) const;  // Betting, chips > 0, pending + chips <= maxBet
    bool addChips(int chips);
    bool canClearBet() const;
    bool clearBet();
    bool canDeal() const;               // Betting and kMinBet <= pending <= maxBet
    bool deal();                        // placeBet(pendingBet())
    // Places `amount` directly and deals: legal only in Betting with kMinBet <= amount <= maxBet.
    bool placeBet(int amount);

    // ---- PlayerTurn (all act on the active hand) ----
    std::size_t activeHand() const;
    bool canHit() const;
    bool hit();
    bool canStand() const;
    bool stand();
    bool canDoubleDown() const;
    bool doubleDown();
    bool canSplit() const;
    bool split();

    // ---- DealerTurn: call repeatedly (the GUI paces the calls) ----
    // First step flips the hole card; each later step draws one card while the
    // dealer must hit; the final step settles and moves to RoundOver.
    // Returns false (no change) outside DealerTurn.
    bool canDealerStep() const;
    bool dealerStep();

    // ---- RoundOver ----
    // Returns all cards to the discard pile, then GameOver if bankroll < kMinBet,
    // otherwise reshuffles if 75% was dealt and goes to Betting.
    bool canNextRound() const;
    bool nextRound();

    // ---- GameOver ----
    // Legal in GameOver when the starting bankroll is at least kMinBet. Resets the
    // bankroll, runs the same reshuffle check as nextRound(), and goes to Betting.
    bool canPlayAgain() const;
    bool playAgain();

    // TEST SEAM: lets tests stack the shoe (Shoe::stackTop moves existing cards only,
    // so the 312 invariant still holds). Not used by the GUI.
    Shoe& shoeForTesting();

    // ---- read-only queries ----
    const Player& player() const;
    const Dealer& dealer() const;
    int bankroll() const;
    int currentBet() const;      // pending bet while Betting, else total of all hand bets
    const std::vector<HandResult>& results() const;   // filled in RoundOver
    int roundNet() const;
    int cardsInShoe() const;     // draw pile size
    int totalCardsAccounted() const;   // shoe + hands; must always be 312
    bool holeCardRevealed() const;
    bool reshuffledThisRound() const;  // true from the reshuffle until the next deal
    bool dealerHadBlackjack() const;   // round ended on the dealer's peek

private:
    void dealInitialCards();
    void advanceTurn();          // finishes bust/21 hands, moves to next hand or DealerTurn
    void settle();
    void enterBetting();         // single entry into Betting: reshuffle check + rebet

    Shoe shoe_;
    Player player_;
    Dealer dealer_;
    int startingBankroll_;
    State state_ = State::Betting;
    int pendingBet_ = 0;
    int lastBet_ = 0;
    std::size_t active_ = 0;
    std::vector<HandResult> results_;
    bool reshuffled_ = false;
    bool dealerBlackjack_ = false;
};

#endif
