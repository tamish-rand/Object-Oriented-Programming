#include "BlackjackTable.h"

#include <algorithm>

BlackjackTable::BlackjackTable(std::optional<unsigned> seed, int startingBankroll)
    : shoe_(seed), player_(startingBankroll), dealer_(), startingBankroll_(startingBankroll) {
    if (player_.bankroll() < Rules::kMinBet) state_ = State::GameOver;
}

BlackjackTable::State BlackjackTable::state() const { return state_; }

// ------------------------------------------------------------------ betting

int BlackjackTable::pendingBet() const { return pendingBet_; }

int BlackjackTable::maxBet() const { return std::min(Rules::kMaxBet, player_.bankroll()); }

bool BlackjackTable::canAddChips(int chips) const {
    return state_ == State::Betting && chips > 0 && pendingBet_ + chips <= maxBet();
}

bool BlackjackTable::addChips(int chips) {
    if (!canAddChips(chips)) return false;
    pendingBet_ += chips;
    return true;
}

bool BlackjackTable::canClearBet() const { return state_ == State::Betting && pendingBet_ > 0; }

bool BlackjackTable::clearBet() {
    if (!canClearBet()) return false;
    pendingBet_ = 0;
    return true;
}

bool BlackjackTable::canDeal() const {
    return state_ == State::Betting && pendingBet_ >= Rules::kMinBet && pendingBet_ <= maxBet();
}

bool BlackjackTable::deal() {
    if (!canDeal()) return false;
    return placeBet(pendingBet_);
}

bool BlackjackTable::placeBet(int amount) {
    if (state_ != State::Betting || amount < Rules::kMinBet || amount > maxBet()) return false;
    if (!player_.placeBet(amount)) return false;   // Player re-checks the bankroll
    pendingBet_ = amount;
    lastBet_ = amount;
    reshuffled_ = false;
    dealerBlackjack_ = false;
    results_.clear();

    dealInitialCards();

    if (dealer_.peekForBlackjack()) {
        // Rule 1: silent peek found blackjack -> reveal, end the round now.
        dealerBlackjack_ = true;
        dealer_.revealHole();
        settle();
    } else if (player_.hand(0).isBlackjack()) {
        // Rule 6: natural paid immediately, no player action.
        dealer_.revealHole();
        settle();
    } else {
        state_ = State::PlayerTurn;
        active_ = 0;
        advanceTurn();
    }
    return true;
}

void BlackjackTable::dealInitialCards() {
    // Deal order: player, dealer up, player, dealer hole.
    player_.hit(shoe_);
    dealer_.hit(shoe_);
    player_.hit(shoe_);
    dealer_.hit(shoe_);
}

// ------------------------------------------------------------------ player turn

std::size_t BlackjackTable::activeHand() const {
    const std::size_t n = player_.handCount();
    return active_ < n ? active_ : n - 1;
}

bool BlackjackTable::canHit() const {
    if (state_ != State::PlayerTurn) return false;
    const Hand& h = player_.hand(active_);
    return !h.isFinished() && !h.isBust();
}

bool BlackjackTable::hit() {
    if (!canHit()) return false;
    if (!player_.hit(shoe_, active_)) return false;   // model refuses finished/bust hands too
    advanceTurn();
    return true;
}

bool BlackjackTable::canStand() const {
    return state_ == State::PlayerTurn && !player_.hand(active_).isFinished();
}

bool BlackjackTable::stand() {
    if (!canStand()) return false;
    player_.stand(active_);
    advanceTurn();
    return true;
}

bool BlackjackTable::canDoubleDown() const {
    return state_ == State::PlayerTurn && player_.canDoubleDown(active_);
}

bool BlackjackTable::doubleDown() {
    if (!canDoubleDown()) return false;
    if (!player_.doubleDown(shoe_, active_)) return false;
    advanceTurn();
    return true;
}

bool BlackjackTable::canSplit() const {
    return state_ == State::PlayerTurn && player_.canSplit(active_);
}

bool BlackjackTable::split() {
    if (!canSplit()) return false;
    if (!player_.split(shoe_, active_)) return false;
    advanceTurn();   // split aces are already finished, so this may go straight to the dealer
    return true;
}

void BlackjackTable::advanceTurn() {
    while (active_ < player_.handCount()) {
        const Hand& h = player_.hand(active_);
        // Same policy as the console: a bust hand is over, a hand at 21 stands automatically.
        if (!h.isFinished() && (h.isBust() || h.total() == 21)) player_.stand(active_);
        if (!player_.hand(active_).isFinished()) return;   // waiting for the player
        ++active_;
    }
    // Every hand is finished. The hole card is still hidden here; the first
    // dealerStep() flips it, so it is never face up during the player's turn.
    state_ = State::DealerTurn;
}

// ------------------------------------------------------------------ dealer turn

bool BlackjackTable::canDealerStep() const { return state_ == State::DealerTurn; }

bool BlackjackTable::dealerStep() {
    if (!canDealerStep()) return false;
    if (dealer_.isHoleHidden()) {
        dealer_.revealHole();
        return true;
    }
    // The dealer does not draw if every player hand busted.
    if (!player_.allHandsBust() && dealer_.drawStep(shoe_)) return true;
    dealer_.stand();
    settle();
    return true;
}

void BlackjackTable::settle() {
    results_.clear();
    for (std::size_t i = 0; i < player_.handCount(); ++i) {
        const Hand& h = player_.hand(i);
        const Outcome o = Rules::evaluate(h, dealer_.hand());
        const int returned = Rules::payout(o, h.bet());
        player_.collect(returned);
        results_.push_back({o, h.bet(), returned - h.bet()});
    }
    state_ = State::RoundOver;
}

// ------------------------------------------------------------------ between rounds

bool BlackjackTable::canNextRound() const { return state_ == State::RoundOver; }

bool BlackjackTable::nextRound() {
    if (!canNextRound()) return false;
    player_.returnCards(shoe_);
    dealer_.returnCards(shoe_);
    results_.clear();
    dealerBlackjack_ = false;
    active_ = 0;

    if (player_.bankroll() < Rules::kMinBet) {
        pendingBet_ = 0;
        state_ = State::GameOver;   // playAgain() will run the reshuffle check via enterBetting()
        return true;
    }
    enterBetting();
    return true;
}

bool BlackjackTable::canPlayAgain() const {
    return state_ == State::GameOver && startingBankroll_ >= Rules::kMinBet;
}

bool BlackjackTable::playAgain() {
    if (!canPlayAgain()) return false;
    // Cards were already returned by nextRound(); a fresh Player resets bankroll and hands.
    player_.returnCards(shoe_);
    dealer_.returnCards(shoe_);
    player_ = Player(startingBankroll_);
    lastBet_ = 0;
    results_.clear();
    enterBetting();
    return true;
}

void BlackjackTable::enterBetting() {
    // The ONLY way into a new Betting phase (nextRound and playAgain both use it), so the
    // 75% reshuffle check can never be skipped. Every card is back in the shoe here.
    if (shoe_.needsReshuffle()) {
        shoe_.reshuffle();
        reshuffled_ = true;   // shown as the reshuffle notice until the next deal
    }
    // Offer the previous bet again, limited to what is affordable now (0 after Play Again).
    const int rebet = std::min(lastBet_, maxBet());
    pendingBet_ = rebet >= Rules::kMinBet ? rebet : 0;
    state_ = State::Betting;
}

Shoe& BlackjackTable::shoeForTesting() { return shoe_; }

// ------------------------------------------------------------------ queries

const Player& BlackjackTable::player() const { return player_; }
const Dealer& BlackjackTable::dealer() const { return dealer_; }
int BlackjackTable::bankroll() const { return player_.bankroll(); }

int BlackjackTable::currentBet() const {
    if (state_ == State::Betting || state_ == State::GameOver) return pendingBet_;
    int sum = 0;
    for (std::size_t i = 0; i < player_.handCount(); ++i) sum += player_.hand(i).bet();
    return sum;
}

const std::vector<BlackjackTable::HandResult>& BlackjackTable::results() const { return results_; }

int BlackjackTable::roundNet() const {
    int net = 0;
    for (const HandResult& r : results_) net += r.net;
    return net;
}

int BlackjackTable::cardsInShoe() const { return shoe_.drawPileSize(); }

int BlackjackTable::totalCardsAccounted() const {
    return shoe_.totalCards() + player_.cardCount() + dealer_.cardCount();
}

bool BlackjackTable::holeCardRevealed() const { return !dealer_.isHoleHidden(); }

bool BlackjackTable::reshuffledThisRound() const { return reshuffled_; }

bool BlackjackTable::dealerHadBlackjack() const { return dealerBlackjack_; }
