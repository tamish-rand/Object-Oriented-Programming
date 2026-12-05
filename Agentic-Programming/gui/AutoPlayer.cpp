#include "AutoPlayer.h"

#include <vector>

namespace {
using State = BlackjackTable::State;

constexpr float kActionDelay = 0.05f;
constexpr float kRoundOverDelay = 0.25f;

// Action indices: random legal moves + illegal-move probes.
enum Action { A_CHIP10, A_CHIP25, A_CHIP100, A_CHIP500, A_CLEAR, A_DEAL, A_HIT, A_STAND,
              A_DOUBLE, A_SPLIT, A_DEALER_STEP, A_NEXT_ROUND, A_PLAY_AGAIN, A_COUNT };

const char* kActionNames[A_COUNT] = {"+10", "+25", "+100", "+500", "clear", "deal", "hit", "stand",
                                     "double", "split", "dealerStep", "nextRound", "playAgain"};
}  // namespace

AutoPlayer::AutoPlayer(int rounds, unsigned seed) : rounds_(rounds), rng_(seed) {}

bool AutoPlayer::finished() const { return roundsDone_ >= rounds_; }
bool AutoPlayer::failed() const { return failed_; }
int AutoPlayer::roundsDone() const { return roundsDone_; }
int AutoPlayer::totalRounds() const { return rounds_; }

bool AutoPlayer::legalNow(const BlackjackTable& t, int action) {
    switch (action) {
        case A_CHIP10:      return t.canAddChips(10);
        case A_CHIP25:      return t.canAddChips(25);
        case A_CHIP100:     return t.canAddChips(100);
        case A_CHIP500:     return t.canAddChips(500);
        case A_CLEAR:       return t.canClearBet();
        case A_DEAL:        return t.canDeal();
        case A_HIT:         return t.canHit();
        case A_STAND:       return t.canStand();
        case A_DOUBLE:      return t.canDoubleDown();
        case A_SPLIT:       return t.canSplit();
        case A_DEALER_STEP: return t.canDealerStep();
        case A_NEXT_ROUND:  return t.canNextRound();
        case A_PLAY_AGAIN:  return t.canPlayAgain();
        default:            return false;
    }
}

AutoPlayer::Attempt AutoPlayer::attempt(BlackjackTable& t, int action) {
    Attempt r{legalNow(t, action), false};
    switch (action) {
        case A_CHIP10:      r.accepted = t.addChips(10); break;
        case A_CHIP25:      r.accepted = t.addChips(25); break;
        case A_CHIP100:     r.accepted = t.addChips(100); break;
        case A_CHIP500:     r.accepted = t.addChips(500); break;
        case A_CLEAR:       r.accepted = t.clearBet(); break;
        case A_DEAL:        r.accepted = t.deal(); break;
        case A_HIT:         r.accepted = t.hit(); break;
        case A_STAND:       r.accepted = t.stand(); break;
        case A_DOUBLE:      r.accepted = t.doubleDown(); break;
        case A_SPLIT:       r.accepted = t.split(); break;
        case A_DEALER_STEP: r.accepted = t.dealerStep(); break;
        case A_NEXT_ROUND:  r.accepted = t.nextRound(); break;
        case A_PLAY_AGAIN:  r.accepted = t.playAgain(); break;
        default: break;
    }
    return r;
}

void AutoPlayer::tick(BlackjackTable& t, float dt) {
    if (failed_ || finished()) return;
    timer_ += dt;
    const State st = t.state();
    if (timer_ < (st == State::RoundOver ? kRoundOverDelay : kActionDelay)) return;
    timer_ = 0.0f;

    std::uniform_real_distribution<float> coin(0.0f, 1.0f);

    // 1) Probe: pick any action; if it is illegal right now the model MUST refuse it.
    if (coin(rng_) < 0.3f) {
        std::uniform_int_distribution<int> any(0, A_COUNT - 1);
        const int a = any(rng_);
        if (!legalNow(t, a)) {
            ++illegalProbes_;
            if (attempt(t, a).accepted) fail(std::string("illegal action '") + kActionNames[a] + "' was accepted");
            return;
        }
    }

    // 2) One random LEGAL action for the current state.
    auto doLegal = [&](int a) {
        if (!attempt(t, a).accepted) fail(std::string("legal action '") + kActionNames[a] + "' was refused");
    };
    switch (st) {
        case State::Betting: {
            if (t.canDeal() && coin(rng_) < 0.4f) { doLegal(A_DEAL); return; }
            std::vector<int> legal;
            for (int a : {A_CHIP10, A_CHIP25, A_CHIP100, A_CHIP500, A_CLEAR}) {
                if (legalNow(t, a)) legal.push_back(a);
            }
            if (legal.empty()) {
                if (t.canDeal()) doLegal(A_DEAL);
                return;
            }
            std::uniform_int_distribution<std::size_t> pick(0, legal.size() - 1);
            doLegal(legal[pick(rng_)]);
            return;
        }
        case State::PlayerTurn: {
            std::vector<int> legal;
            for (int a : {A_HIT, A_STAND, A_DOUBLE, A_SPLIT}) {
                if (legalNow(t, a)) legal.push_back(a);
            }
            if (legal.empty()) { fail("player turn with no legal action"); return; }
            std::uniform_int_distribution<std::size_t> pick(0, legal.size() - 1);
            doLegal(legal[pick(rng_)]);
            return;
        }
        case State::DealerTurn:
            return;   // paced by GuiGame, exactly as in normal play
        case State::RoundOver:
            ++roundsDone_;
            if (!finished()) doLegal(A_NEXT_ROUND);
            return;
        case State::GameOver:
            if (t.canPlayAgain()) doLegal(A_PLAY_AGAIN);
            else fail("game over and Play Again is not allowed");
            return;
    }
}

void AutoPlayer::checkInvariants(const BlackjackTable& t, const TableView& view) {
    ++framesChecked_;
    if (t.totalCardsAccounted() != Shoe::kTotalCards) {
        fail("card count is " + std::to_string(t.totalCardsAccounted()) + ", expected 312");
    }
    if (t.bankroll() < 0) fail("bankroll went negative: " + std::to_string(t.bankroll()));
    const State st = t.state();
    if (st == State::Betting || st == State::PlayerTurn) {
        if (t.holeCardRevealed() && t.dealer().cardCount() >= 2) {
            fail("model revealed the hole card during Betting/PlayerTurn");
        }
        if (view.holeDrawnFaceUp()) fail("hole card was DRAWN face up during Betting/PlayerTurn");
    }
    if (view.holeGuardTriggered()) fail("TableView had to suppress an early hole-card reveal");
    // A new Betting phase must never start from a shoe that is 75% or more dealt.
    if (st == State::Betting && t.cardsInShoe() <= Shoe::kTotalCards - Shoe::kReshuffleAt) {
        fail("betting started with " + std::to_string(t.cardsInShoe()) + " cards left (missed reshuffle)");
    }
}

void AutoPlayer::fail(const std::string& message) {
    if (failed_) return;
    failed_ = true;
    failure_ = message;
}

std::string AutoPlayer::report(const BlackjackTable& t) const {
    if (failed_) return "AUTOPLAY FAIL after " + std::to_string(roundsDone_) + " rounds: " + failure_;
    if (!finished()) {
        return "AUTOPLAY STOPPED: window closed after " + std::to_string(roundsDone_) + " of " +
               std::to_string(rounds_) + " rounds; no invariant failed (" + std::to_string(framesChecked_) +
               " frames checked).";
    }
    return "AUTOPLAY PASS: " + std::to_string(roundsDone_) + " rounds, " + std::to_string(framesChecked_) +
           " frames checked, " + std::to_string(illegalProbes_) + " illegal actions probed and refused, " +
           "final bankroll " + std::to_string(t.bankroll()) + ", cards " +
           std::to_string(t.totalCardsAccounted()) + "/312.";
}

int AutoPlayer::exitCode() const { return failed_ ? 1 : 0; }
