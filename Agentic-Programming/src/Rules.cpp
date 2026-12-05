#include "Rules.h"

Outcome Rules::evaluate(const Hand& player, const Hand& dealer) {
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

int Rules::payout(Outcome outcome, int bet) {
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
