#ifndef BLACKJACK_PLAYER_H
#define BLACKJACK_PLAYER_H

#include "Bettor.h"
#include "Participant.h"

// Player: the human-controlled participant. Holds the bankroll and one or two
// hands (two only after a split). Enforces the legality of double and split;
// it does NOT read input (InputHandler) or decide outcomes (Game).
class Player : public Participant, public Bettor {
public:
    static constexpr int kStartingBankroll = 1000;

    explicit Player(int startingBankroll = kStartingBankroll);

    // Bettor
    int bankroll() const override;
    bool placeBet(int amount) override;
    bool canDoubleDown(std::size_t handIndex) const override;
    bool doubleDown(Shoe& shoe, std::size_t handIndex) override;
    bool canSplit(std::size_t handIndex) const override;
    bool split(Shoe& shoe, std::size_t handIndex) override;
    void collect(int chips) override;

    // Participant
    void showHand(std::ostream& out) const override;
    void returnCards(Shoe& shoe) override;

    bool hasSplit() const;
    bool allHandsBust() const;

private:
    int bankroll_;
    bool splitUsed_ = false;   // split allowed once per round
};

#endif
