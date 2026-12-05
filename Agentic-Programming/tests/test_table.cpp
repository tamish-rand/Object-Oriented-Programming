// Unit tests for BlackjackTable, the UI-independent GUI state machine (Tester agent, Phase 2).
// No raylib, no window. Same style as test_blackjack.cpp: one line per check,
//   "[PASS|FAIL] T<id> <name> | setup: ... | expected: ... | actual: ...".
//
// Build (from Agentic-Programming/):
//   g++ -std=c++17 -Wall -Wextra -Isrc -o tests/run_table_tests tests/test_table.cpp
//       src/Card.cpp src/Shoe.cpp src/Hand.cpp src/Participant.cpp src/Bettor.cpp
//       src/Player.cpp src/Dealer.cpp src/Rules.cpp src/BlackjackTable.cpp
//
// Stacked shoes: since Phase 2 iteration 2 the tests use the documented test seam
// BlackjackTable::shoeForTesting() and the existing Shoe::stackTop() (which only moves
// existing cards). Iteration 1 used a private-access idiom instead; it was removed.
// Deal order is player, dealer up, player, dealer hole, then later draws in order.

#include <exception>
#include <functional>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "BlackjackTable.h"

Shoe& shoeOf(BlackjackTable& t) { return t.shoeForTesting(); }

namespace {

using State = BlackjackTable::State;
const Rank A = Rank::Ace, K = Rank::King, Q = Rank::Queen, J = Rank::Jack, T = Rank::Ten;
const Rank N9 = Rank::Nine, N8 = Rank::Eight, N7 = Rank::Seven, N6 = Rank::Six, N5 = Rank::Five,
           N4 = Rank::Four, N3 = Rank::Three, N2 = Rank::Two;

int g_pass = 0, g_fail = 0, g_id = 0;
std::string g_setup = "-";

std::string str(bool v) { return v ? "true" : "false"; }
std::string str(int v) { return std::to_string(v); }
std::string str(std::size_t v) { return std::to_string(v); }
std::string str(const std::string& v) { return v; }
std::string str(State s) {
    switch (s) {
        case State::Betting: return "Betting";
        case State::PlayerTurn: return "PlayerTurn";
        case State::DealerTurn: return "DealerTurn";
        case State::RoundOver: return "RoundOver";
        case State::GameOver: return "GameOver";
    }
    return "?";
}
std::string str(Outcome o) {
    switch (o) {
        case Outcome::Blackjack: return "Blackjack";
        case Outcome::Win: return "Win";
        case Outcome::DealerBust: return "DealerBust";
        case Outcome::Push: return "Push";
        case Outcome::Lose: return "Lose";
        case Outcome::Bust: return "Bust";
    }
    return "?";
}

void report(const std::string& name, bool ok, const std::string& expected, const std::string& actual) {
    ++g_id;
    if (ok) ++g_pass; else ++g_fail;
    std::cout << (ok ? "[PASS] " : "[FAIL] ") << "T" << (g_id < 10 ? "00" : g_id < 100 ? "0" : "") << g_id
              << " " << name << " | setup: " << g_setup << " | expected: " << expected << " | actual: " << actual
              << "\n";
}

#define CHECK(name, cond)                                  \
    do {                                                   \
        const bool c_ = static_cast<bool>(cond);           \
        report((name), c_, "true", c_ ? "true" : "false"); \
    } while (0)
#define CHECK_EQ(name, actual, expected)              \
    do {                                              \
        auto a_ = (actual);                           \
        auto e_ = (expected);                         \
        report((name), a_ == e_, str(e_), str(a_));   \
    } while (0)

void guarded(const std::string& group, const std::function<void()>& body) {
    try {
        body();
    } catch (const std::exception& e) {
        report(group + " threw an exception", false, "no exception", e.what());
    } catch (...) {
        report(group + " threw an exception", false, "no exception", "unknown");
    }
}

// Fresh table with the given ranks on top of the shoe (ranks[0] drawn first).
BlackjackTable table(const std::vector<Rank>& ranks, int bankroll = 1000, unsigned seed = 1) {
    BlackjackTable t(seed, bankroll);
    if (!shoeOf(t).stackTop(ranks)) throw std::runtime_error("stackTop failed");
    return t;
}

// Everything observable about the table, to prove that a refused action changed nothing.
struct Snap {
    State st;
    int shoe, discard, bank, pend, bet, pc, dc, hands, results, net;
    std::size_t active;
    bool hole;
    std::string pcards, dcards;
    bool operator==(const Snap& o) const {
        return st == o.st && shoe == o.shoe && discard == o.discard && bank == o.bank && pend == o.pend &&
               bet == o.bet && pc == o.pc && dc == o.dc && hands == o.hands && results == o.results &&
               net == o.net && active == o.active && hole == o.hole && pcards == o.pcards && dcards == o.dcards;
    }
};
Snap snap(BlackjackTable& t) {
    std::string pcs;
    for (std::size_t i = 0; i < t.player().handCount(); ++i) pcs += t.player().hand(i).cardsString() + "|";
    return {t.state(), t.cardsInShoe(), shoeOf(t).discardPileSize(), t.bankroll(), t.pendingBet(), t.currentBet(),
            t.player().cardCount(), t.dealer().cardCount(), static_cast<int>(t.player().handCount()),
            static_cast<int>(t.results().size()), t.roundNet(), t.activeHand(), t.holeCardRevealed(), pcs,
            t.dealer().hand().cardsString()};
}
std::string describe(const Snap& s) {
    std::ostringstream o;
    o << str(s.st) << " shoe=" << s.shoe << " bank=" << s.bank << " pend=" << s.pend << " cards P" << s.pc << "/D"
      << s.dc;
    return o.str();
}

// Calls an action that must be refused and checks it returned false with no change.
void refused(BlackjackTable& t, const std::string& what, const std::function<bool(BlackjackTable&)>& act) {
    const Snap before = snap(t);
    const bool r = act(t);
    const Snap after = snap(t);
    const bool ok = !r && before == after;
    report(what + " refused in " + str(before.st) + ", nothing changes", ok, "false, " + describe(before),
           str(r) + ", " + describe(after));
}

// Plays the dealer to the end.
int finishDealer(BlackjackTable& t) {
    int steps = 0;
    while (t.state() == State::DealerTurn && steps < 50) {
        t.dealerStep();
        ++steps;
    }
    return steps;
}

// =============================================================== state machine order
void testStateOrder() {
    g_setup = "new table, seed 1";
    BlackjackTable t0(1u);
    CHECK_EQ("new table starts in Betting", t0.state(), State::Betting);
    CHECK_EQ("new table bankroll 1000", t0.bankroll(), 1000);
    CHECK_EQ("new table pending bet 0", t0.pendingBet(), 0);
    CHECK_EQ("new table 312 cards in shoe", t0.cardsInShoe(), 312);
    CHECK_EQ("new table totalCardsAccounted 312", t0.totalCardsAccounted(), 312);

    g_setup = "stack P 10,8 / D 9,8; bet 100; stand";
    BlackjackTable t = table({T, N9, N8, N8});
    CHECK("placeBet(100) accepted", t.placeBet(100));
    CHECK_EQ("Betting -> PlayerTurn after the deal", t.state(), State::PlayerTurn);
    CHECK_EQ("bet taken: bankroll 900", t.bankroll(), 900);
    CHECK_EQ("currentBet 100 during PlayerTurn", t.currentBet(), 100);
    CHECK_EQ("player 2 cards, dealer 2 cards", t.player().cardCount() * 10 + t.dealer().cardCount(), 22);
    CHECK_EQ("shoe 308 after initial deal", t.cardsInShoe(), 308);
    CHECK_EQ("312 accounted during PlayerTurn", t.totalCardsAccounted(), 312);
    CHECK("stand accepted", t.stand());
    CHECK_EQ("PlayerTurn -> DealerTurn after stand", t.state(), State::DealerTurn);
    CHECK("dealerStep 1 accepted (flip)", t.dealerStep());
    CHECK_EQ("still DealerTurn after flip", t.state(), State::DealerTurn);
    CHECK("dealerStep 2 accepted (dealer 17 settles)", t.dealerStep());
    CHECK_EQ("DealerTurn -> RoundOver", t.state(), State::RoundOver);
    CHECK_EQ("one result, Win", t.results().size() == 1 ? str(t.results()[0].outcome) : std::string("none"),
             std::string("Win"));
    CHECK_EQ("bankroll 1100 after 18 vs 17", t.bankroll(), 1100);
    CHECK_EQ("roundNet +100", t.roundNet(), 100);
    CHECK("nextRound accepted", t.nextRound());
    CHECK_EQ("RoundOver -> Betting", t.state(), State::Betting);
    CHECK_EQ("all 312 cards back in shoe (draw+discard)", shoeOf(t).totalCards(), 312);
    CHECK_EQ("hands empty after nextRound", t.player().cardCount() + t.dealer().cardCount(), 0);
    CHECK_EQ("previous bet 100 re-offered as pending", t.pendingBet(), 100);
    CHECK_EQ("results cleared after nextRound", static_cast<int>(t.results().size()), 0);

    g_setup = "bankroll 100, stack P 10,7 / D 10,9; bet 100; stand";
    BlackjackTable g = table({T, T, N7, N9}, 100);
    g.placeBet(100);
    g.stand();
    finishDealer(g);
    CHECK_EQ("lost all-in: bankroll 0 in RoundOver", g.bankroll(), 0);
    CHECK("nextRound accepted", g.nextRound());
    CHECK_EQ("RoundOver -> GameOver when bankroll < 10", g.state(), State::GameOver);
    CHECK("playAgain accepted", g.playAgain());
    CHECK_EQ("GameOver -> Betting after Play Again", g.state(), State::Betting);
}

// =============================================================== refused actions
void testRefusedActions() {
    g_setup = "new table (Betting), pending 0";
    BlackjackTable b(2u);
    refused(b, "hit", [](BlackjackTable& t) { return t.hit(); });
    refused(b, "stand", [](BlackjackTable& t) { return t.stand(); });
    refused(b, "doubleDown", [](BlackjackTable& t) { return t.doubleDown(); });
    refused(b, "split", [](BlackjackTable& t) { return t.split(); });
    refused(b, "dealerStep", [](BlackjackTable& t) { return t.dealerStep(); });
    refused(b, "nextRound", [](BlackjackTable& t) { return t.nextRound(); });
    refused(b, "playAgain", [](BlackjackTable& t) { return t.playAgain(); });
    refused(b, "deal with pending 0", [](BlackjackTable& t) { return t.deal(); });
    refused(b, "clearBet with pending 0", [](BlackjackTable& t) { return t.clearBet(); });
    CHECK("can* queries all false in Betting",
          !b.canHit() && !b.canStand() && !b.canDoubleDown() && !b.canSplit());

    g_setup = "stack P 10,6 / D 9,7; bet 100 (PlayerTurn)";
    BlackjackTable p = table({T, N9, N6, N7});
    p.placeBet(100);
    refused(p, "placeBet(100)", [](BlackjackTable& t) { return t.placeBet(100); });
    refused(p, "addChips(10)", [](BlackjackTable& t) { return t.addChips(10); });
    refused(p, "clearBet", [](BlackjackTable& t) { return t.clearBet(); });
    refused(p, "deal", [](BlackjackTable& t) { return t.deal(); });
    refused(p, "dealerStep", [](BlackjackTable& t) { return t.dealerStep(); });
    refused(p, "nextRound", [](BlackjackTable& t) { return t.nextRound(); });
    refused(p, "playAgain", [](BlackjackTable& t) { return t.playAgain(); });
    refused(p, "split on 10,6 (not a pair)", [](BlackjackTable& t) { return t.split(); });
    CHECK("canAddChips/canDeal/canClearBet false in PlayerTurn",
          !p.canAddChips(10) && !p.canDeal() && !p.canClearBet());

    g_setup = "stack P 10,6 / D 9,7; bet 100; stand (DealerTurn, hole hidden)";
    BlackjackTable d = table({T, N9, N6, N7});
    d.placeBet(100);
    d.stand();
    refused(d, "hit", [](BlackjackTable& t) { return t.hit(); });
    refused(d, "stand", [](BlackjackTable& t) { return t.stand(); });
    refused(d, "doubleDown", [](BlackjackTable& t) { return t.doubleDown(); });
    refused(d, "split", [](BlackjackTable& t) { return t.split(); });
    refused(d, "placeBet(50)", [](BlackjackTable& t) { return t.placeBet(50); });
    refused(d, "addChips(25)", [](BlackjackTable& t) { return t.addChips(25); });
    refused(d, "nextRound", [](BlackjackTable& t) { return t.nextRound(); });
    refused(d, "playAgain", [](BlackjackTable& t) { return t.playAgain(); });

    g_setup = "stack P 10,8 / D 9,8; bet 100; stand; dealer done (RoundOver)";
    BlackjackTable r = table({T, N9, N8, N8});
    r.placeBet(100);
    r.stand();
    finishDealer(r);
    refused(r, "hit", [](BlackjackTable& t) { return t.hit(); });
    refused(r, "stand", [](BlackjackTable& t) { return t.stand(); });
    refused(r, "doubleDown", [](BlackjackTable& t) { return t.doubleDown(); });
    refused(r, "split", [](BlackjackTable& t) { return t.split(); });
    refused(r, "dealerStep", [](BlackjackTable& t) { return t.dealerStep(); });
    refused(r, "placeBet(100)", [](BlackjackTable& t) { return t.placeBet(100); });
    refused(r, "addChips(10)", [](BlackjackTable& t) { return t.addChips(10); });
    refused(r, "deal", [](BlackjackTable& t) { return t.deal(); });
    refused(r, "playAgain", [](BlackjackTable& t) { return t.playAgain(); });

    g_setup = "bankroll 100, lose 100 -> nextRound (GameOver)";
    BlackjackTable g = table({T, T, N7, N9}, 100);
    g.placeBet(100);
    g.stand();
    finishDealer(g);
    g.nextRound();
    refused(g, "placeBet(10)", [](BlackjackTable& t) { return t.placeBet(10); });
    refused(g, "addChips(10)", [](BlackjackTable& t) { return t.addChips(10); });
    refused(g, "deal", [](BlackjackTable& t) { return t.deal(); });
    refused(g, "hit", [](BlackjackTable& t) { return t.hit(); });
    refused(g, "stand", [](BlackjackTable& t) { return t.stand(); });
    refused(g, "dealerStep", [](BlackjackTable& t) { return t.dealerStep(); });
    refused(g, "nextRound", [](BlackjackTable& t) { return t.nextRound(); });
}

// =============================================================== bet limits
void testBetLimits() {
    g_setup = "new table, bankroll 1000";
    BlackjackTable t(3u);
    refused(t, "placeBet(9)", [](BlackjackTable& x) { return x.placeBet(9); });
    refused(t, "placeBet(0)", [](BlackjackTable& x) { return x.placeBet(0); });
    refused(t, "placeBet(-50)", [](BlackjackTable& x) { return x.placeBet(-50); });
    refused(t, "placeBet(501)", [](BlackjackTable& x) { return x.placeBet(501); });
    CHECK_EQ("maxBet = 500 with bankroll 1000", t.maxBet(), 500);
    refused(t, "addChips(0)", [](BlackjackTable& x) { return x.addChips(0); });
    refused(t, "addChips(-10)", [](BlackjackTable& x) { return x.addChips(-10); });
    refused(t, "addChips(501)", [](BlackjackTable& x) { return x.addChips(501); });
    CHECK("addChips(500) accepted", t.addChips(500));
    refused(t, "addChips(10) above 500", [](BlackjackTable& x) { return x.addChips(10); });
    CHECK_EQ("pending stays 500", t.pendingBet(), 500);
    CHECK("clearBet accepted", t.clearBet());
    CHECK_EQ("pending 0 after clear", t.pendingBet(), 0);
    t.addChips(5);
    CHECK("pending 5: canDeal false (below 10)", !t.canDeal());
    refused(t, "deal with pending 5", [](BlackjackTable& x) { return x.deal(); });
    t.addChips(5);
    CHECK("pending 10: canDeal true", t.canDeal());

    g_setup = "fresh table; placeBet(10)";
    BlackjackTable lo(3u);
    CHECK("placeBet(10) accepted (minimum)", lo.placeBet(10));
    CHECK_EQ("bankroll 990 after bet 10", lo.bankroll(), 990);
    g_setup = "fresh table; placeBet(500)";
    BlackjackTable hi(3u);
    CHECK("placeBet(500) accepted (maximum)", hi.placeBet(500));
    CHECK_EQ("bankroll 500 after bet 500", hi.bankroll(), 500);
    g_setup = "fresh table; chips 100+100+100+100+100 then deal";
    BlackjackTable ch(3u);
    bool all = true;
    for (int i = 0; i < 5; ++i) all = ch.addChips(100) && all;
    CHECK("five +100 chips accepted", all);
    CHECK("deal() accepted with pending 500", ch.deal());
    CHECK_EQ("deal() takes the pending bet: bankroll 500", ch.bankroll(), 500);
    CHECK("deal() leaves Betting", ch.state() != State::Betting);

    g_setup = "bankroll 250";
    BlackjackTable b(4u, 250);
    CHECK_EQ("maxBet = bankroll 250", b.maxBet(), 250);
    refused(b, "placeBet(251) above bankroll", [](BlackjackTable& x) { return x.placeBet(251); });
    b.addChips(100);
    b.addChips(100);
    refused(b, "addChips(100) to 300 > bankroll", [](BlackjackTable& x) { return x.addChips(100); });
    CHECK("addChips(25) to 225 accepted", b.addChips(25));
    CHECK("addChips(25) to 250 accepted", b.addChips(25));
    refused(b, "addChips(10) to 260 > bankroll", [](BlackjackTable& x) { return x.addChips(10); });
    CHECK("deal of the whole 250 bankroll accepted", b.deal());
    CHECK_EQ("bankroll 0 after betting it all", b.bankroll(), 0);

    g_setup = "bankroll 500, bet 300, lose (P 10,7 / D 10,9)";
    BlackjackTable rb = table({T, T, N7, N9}, 500);
    rb.placeBet(300);
    rb.stand();
    finishDealer(rb);
    rb.nextRound();
    CHECK_EQ("re-offered bet reduced to bankroll 200", rb.pendingBet(), 200);
    CHECK("re-offered bet is dealable", rb.canDeal());
}

// =============================================================== double & split
void testDoubleSplit() {
    g_setup = "P 10,6 / D 9,7, bet 100, next card 5";
    BlackjackTable t = table({T, N9, N6, N7, N5});
    t.placeBet(100);
    CHECK("canDoubleDown on first two cards", t.canDoubleDown());
    CHECK("doubleDown accepted", t.doubleDown());
    CHECK_EQ("double: exactly one card drawn (3 cards)", static_cast<int>(t.player().hand(0).size()), 3);
    CHECK_EQ("double: bet 200", t.player().hand(0).bet(), 200);
    CHECK_EQ("double: bankroll 800", t.bankroll(), 800);
    CHECK_EQ("double: turn over -> DealerTurn", t.state(), State::DealerTurn);
    finishDealer(t);
    CHECK_EQ("doubled hand settles with bet 200", t.results().empty() ? -1 : t.results()[0].bet, 200);

    g_setup = "P 5,3 / D 9,7, bet 100; hit 2";
    BlackjackTable h = table({N5, N9, N3, N7, N2});
    h.placeBet(100);
    h.hit();
    refused(h, "doubleDown after a hit", [](BlackjackTable& x) { return x.doubleDown(); });

    g_setup = "bankroll 150, P 5,6 / D 9,7, bet 100 (50 left)";
    BlackjackTable u = table({N5, N9, N6, N7}, 150);
    u.placeBet(100);
    CHECK("canDoubleDown false when unaffordable", !u.canDoubleDown());
    refused(u, "doubleDown unaffordable", [](BlackjackTable& x) { return x.doubleDown(); });

    g_setup = "bankroll 200, P 5,6 / D 9,7, bet 100 (exactly 100 left), next 10";
    BlackjackTable e = table({N5, N9, N6, N7, T}, 200);
    e.placeBet(100);
    CHECK("doubleDown with exactly enough accepted", e.doubleDown());
    CHECK_EQ("bankroll 0 after exact double", e.bankroll(), 0);

    g_setup = "P 8,8 / D 9,7, bet 100; split; next cards 3 (hand1), 10 (hand2), 8 (hand1 hit)";
    BlackjackTable s = table({N8, N9, N8, N7, N3, T, N8});
    s.placeBet(100);
    CHECK("canSplit on 8,8", s.canSplit());
    CHECK("split accepted", s.split());
    CHECK_EQ("two hands after split", static_cast<int>(s.player().handCount()), 2);
    CHECK_EQ("each split hand has 2 cards",
             static_cast<int>(s.player().hand(0).size() * 10 + s.player().hand(1).size()), 22);
    CHECK_EQ("each split hand bet 100", s.player().hand(0).bet() + s.player().hand(1).bet(), 200);
    CHECK_EQ("bankroll 800 after split", s.bankroll(), 800);
    CHECK_EQ("currentBet 200 after split", s.currentBet(), 200);
    CHECK_EQ("active hand 0 after split", s.activeHand(), static_cast<std::size_t>(0));
    CHECK_EQ("still PlayerTurn after split", s.state(), State::PlayerTurn);
    refused(s, "second split (8,3 hand, split used)", [](BlackjackTable& x) { return x.split(); });
    CHECK("double allowed on fresh split hand (8,3)", s.canDoubleDown());
    CHECK("hit hand 1 (8,3 + 8 = 19)", s.hit());
    CHECK("stand hand 1", s.stand());
    CHECK_EQ("active hand moves to hand 2", s.activeHand(), static_cast<std::size_t>(1));
    CHECK_EQ("hand 1 untouched after moving on (19)", s.player().hand(0).total(), 19);
    CHECK("stand hand 2", s.stand());
    CHECK_EQ("after both hands -> DealerTurn", s.state(), State::DealerTurn);
    finishDealer(s);
    CHECK_EQ("two results after split", static_cast<int>(s.results().size()), 2);
    CHECK_EQ("split round: 312 cards accounted after settle", s.totalCardsAccounted(), 312);

    g_setup = "P 8,8 / D 9,7, re-pair: split, next 8 to hand 1";
    BlackjackTable rp = table({N8, N9, N8, N7, N8, T});
    rp.placeBet(100);
    rp.split();
    refused(rp, "resplit of 8,8 (only one split per round)", [](BlackjackTable& x) { return x.split(); });

    g_setup = "P K,Q / D 9,7, bet 100";
    BlackjackTable kq = table({K, N9, Q, N7});
    kq.placeBet(100);
    refused(kq, "split K,Q (different ranks)", [](BlackjackTable& x) { return x.split(); });

    g_setup = "bankroll 150, P 8,8 / D 9,7, bet 100";
    BlackjackTable su = table({N8, N9, N8, N7}, 150);
    su.placeBet(100);
    CHECK("canSplit false when unaffordable", !su.canSplit());
    refused(su, "split unaffordable", [](BlackjackTable& x) { return x.split(); });

    g_setup = "P 8,8 / D 9,7, bet 100; hit 2";
    BlackjackTable sh = table({N8, N9, N8, N7, N2});
    sh.placeBet(100);
    sh.hit();
    refused(sh, "split after a hit (3 cards)", [](BlackjackTable& x) { return x.split(); });

    g_setup = "P A,A / D 9,8, bet 100; split; next K (hand1), 5 (hand2)";
    BlackjackTable aa = table({A, N9, A, N8, K, N5});
    aa.placeBet(100);
    CHECK("split aces accepted", aa.split());
    CHECK("split aces: both hands finished", aa.player().hand(0).isFinished() && aa.player().hand(1).isFinished());
    CHECK_EQ("split aces: one card each (2 cards per hand)",
             static_cast<int>(aa.player().hand(0).size() * 10 + aa.player().hand(1).size()), 22);
    CHECK_EQ("split aces: straight to DealerTurn", aa.state(), State::DealerTurn);
    CHECK("split aces: hit refused", !aa.canHit() && !aa.hit());
    CHECK("split aces: A+K is not blackjack", !aa.player().hand(0).isBlackjack());
    finishDealer(aa);
    CHECK_EQ("split aces: A+K vs 17 is Win (1:1, not 3:2)",
             aa.results().size() == 2 ? str(aa.results()[0].outcome) : std::string("none"), std::string("Win"));
    CHECK_EQ("split aces: A+K net +100", aa.results().size() == 2 ? aa.results()[0].net : -999, 100);
    CHECK_EQ("split aces: A+5 (soft 16) vs 17 Lose net -100",
             aa.results().size() == 2 ? aa.results()[1].net : -999, -100);
    CHECK_EQ("split aces: bankroll 1000 (+100 -100)", aa.bankroll(), 1000);
}

// =============================================================== dealer peek / naturals
void testPeek() {
    g_setup = "P 10,7 / D A,K, bet 100";
    BlackjackTable t = table({T, A, N7, K});
    CHECK("placeBet accepted", t.placeBet(100));
    CHECK_EQ("dealer A-up blackjack: round ends at once (RoundOver)", t.state(), State::RoundOver);
    CHECK("dealerHadBlackjack true", t.dealerHadBlackjack());
    CHECK("hole revealed on dealer blackjack", t.holeCardRevealed());
    CHECK_EQ("player loses 100", t.roundNet(), -100);
    CHECK_EQ("outcome Lose", t.results().empty() ? std::string("none") : str(t.results()[0].outcome),
             std::string("Lose"));
    CHECK("no player action possible", !t.canHit() && !t.canStand() && !t.canDoubleDown() && !t.canSplit());
    CHECK_EQ("player still has 2 cards", t.player().cardCount(), 2);

    g_setup = "P 9,9 / D K,A, bet 100";
    BlackjackTable t2 = table({N9, K, N9, A});
    t2.placeBet(100);
    CHECK_EQ("dealer 10-up blackjack: RoundOver", t2.state(), State::RoundOver);
    CHECK("split refused after peek blackjack", !t2.split());
    CHECK_EQ("bankroll 900", t2.bankroll(), 900);

    g_setup = "P 10,7 / D A,9, bet 100";
    BlackjackTable t3 = table({T, A, N7, N9});
    t3.placeBet(100);
    CHECK_EQ("dealer A-up without blackjack: PlayerTurn", t3.state(), State::PlayerTurn);
    CHECK("hole still hidden (silent peek)", !t3.holeCardRevealed());
    CHECK("dealerHadBlackjack false", !t3.dealerHadBlackjack());

    g_setup = "P A,K / D A,Q, bet 100";
    BlackjackTable t4 = table({A, A, K, Q});
    t4.placeBet(100);
    CHECK_EQ("both blackjack: RoundOver", t4.state(), State::RoundOver);
    CHECK_EQ("both blackjack: Push", t4.results().empty() ? std::string("none") : str(t4.results()[0].outcome),
             std::string("Push"));
    CHECK_EQ("both blackjack: bankroll 1000", t4.bankroll(), 1000);

    g_setup = "P A,K / D 9,7, bet 100";
    BlackjackTable t5 = table({A, N9, K, N7});
    t5.placeBet(100);
    CHECK_EQ("player natural: RoundOver at once", t5.state(), State::RoundOver);
    CHECK_EQ("player natural: Blackjack", t5.results().empty() ? std::string("none") : str(t5.results()[0].outcome),
             std::string("Blackjack"));
    CHECK_EQ("player natural: net +150 (3:2)", t5.roundNet(), 150);
    CHECK_EQ("player natural: bankroll 1150", t5.bankroll(), 1150);
    CHECK_EQ("player natural: dealer drew nothing", t5.dealer().cardCount(), 2);

    g_setup = "P A,J / D 9,7, bet 15";
    BlackjackTable t6 = table({A, N9, J, N7});
    t6.placeBet(15);
    CHECK_EQ("blackjack on 15 pays 22 (3:2 rounded down)", t6.roundNet(), 22);
    CHECK_EQ("bankroll 1022", t6.bankroll(), 1022);
}

// =============================================================== dealer stepping
void testDealerSteps() {
    g_setup = "P 10,9 / D 2,3; stand; dealer draws 4,5,6";
    BlackjackTable t = table({T, N2, N9, N3, N4, N5, N6});
    t.placeBet(100);
    t.stand();
    CHECK("hole hidden at start of DealerTurn", !t.holeCardRevealed());
    t.dealerStep();
    CHECK("step 1 flips the hole card", t.holeCardRevealed());
    CHECK_EQ("step 1 draws nothing (2 cards)", t.dealer().cardCount(), 2);
    t.dealerStep();
    CHECK_EQ("step 2 draws one card (3 cards, total 9)", t.dealer().cardCount() * 100 + t.dealer().hand().total(),
             309);
    CHECK_EQ("still DealerTurn after step 2", t.state(), State::DealerTurn);
    t.dealerStep();
    CHECK_EQ("step 3 draws one card (4 cards, total 14)", t.dealer().cardCount() * 100 + t.dealer().hand().total(),
             414);
    t.dealerStep();
    CHECK_EQ("step 4 draws one card (5 cards, total 20)", t.dealer().cardCount() * 100 + t.dealer().hand().total(),
             520);
    CHECK_EQ("still DealerTurn at 20 until the settle step", t.state(), State::DealerTurn);
    t.dealerStep();
    CHECK_EQ("step 5 settles: RoundOver, no extra card", t.dealer().cardCount() * 10 + (t.state() == State::RoundOver),
             51);
    CHECK_EQ("19 vs 20: Lose", t.results().empty() ? std::string("none") : str(t.results()[0].outcome),
             std::string("Lose"));

    g_setup = "P 10,9 / D 10,7; stand";
    BlackjackTable h = table({T, T, N9, N7, N5});
    h.placeBet(100);
    h.stand();
    int steps = finishDealer(h);
    CHECK_EQ("hard 17: dealer stands (2 cards)", h.dealer().cardCount(), 2);
    CHECK_EQ("hard 17: flip + settle = 2 steps", steps, 2);

    g_setup = "P 10,9 / D A,6 (soft 17, no BJ); stand";
    BlackjackTable s = table({T, A, N9, N6, N5});
    s.placeBet(100);
    CHECK_EQ("A-up 6-hole: PlayerTurn", s.state(), State::PlayerTurn);
    s.stand();
    finishDealer(s);
    CHECK_EQ("soft 17 (A,6): dealer stands, 2 cards", s.dealer().cardCount(), 2);
    CHECK_EQ("19 vs soft 17: Win", s.results().empty() ? std::string("none") : str(s.results()[0].outcome),
             std::string("Win"));

    g_setup = "P 10,9 / D 2,4; stand; dealer draws A (soft 17), then 10 available";
    BlackjackTable s2 = table({T, N2, N9, N4, A, T});
    s2.placeBet(100);
    s2.stand();
    finishDealer(s2);
    CHECK_EQ("drawn soft 17 (2,4,A): dealer stands at 3 cards", s2.dealer().cardCount(), 3);
    CHECK("dealer total 17 soft", s2.dealer().hand().total() == 17 && s2.dealer().hand().isSoft());

    g_setup = "P 10,9 / D 10,6; stand; dealer draws 5";
    BlackjackTable d16 = table({T, T, N9, N6, N5});
    d16.placeBet(100);
    d16.stand();
    finishDealer(d16);
    CHECK_EQ("dealer 16 must hit: 21 with 3 cards", d16.dealer().cardCount() * 100 + d16.dealer().hand().total(), 321);

    g_setup = "P 10,6 / D 5,6; hit 10 (bust)";
    BlackjackTable b = table({T, N5, N6, N6, T, T});
    b.placeBet(100);
    b.hit();
    CHECK_EQ("player bust -> DealerTurn automatically", b.state(), State::DealerTurn);
    const int shoeBefore = b.cardsInShoe();
    steps = finishDealer(b);
    CHECK_EQ("all hands bust: dealer draws no card (2 cards at 11)", b.dealer().cardCount(), 2);
    CHECK_EQ("all hands bust: shoe unchanged during dealer turn", b.cardsInShoe(), shoeBefore);
    CHECK("all hands bust: hole still flipped", b.holeCardRevealed());
    CHECK_EQ("all hands bust: outcome Bust", b.results().empty() ? std::string("none") : str(b.results()[0].outcome),
             std::string("Bust"));
    CHECK_EQ("all hands bust: flip + settle = 2 steps", steps, 2);

    g_setup = "P 8,8 / D 5,6; split; 6,6; hit 10 each (both bust)";
    BlackjackTable bb = table({N8, N5, N8, N6, N6, N6, T, T, T});
    bb.placeBet(100);
    bb.split();
    bb.hit();
    CHECK_EQ("split hand 1 bust moves to hand 2", bb.activeHand(), static_cast<std::size_t>(1));
    bb.hit();
    CHECK_EQ("both split hands bust -> DealerTurn", bb.state(), State::DealerTurn);
    finishDealer(bb);
    CHECK_EQ("both split hands bust: dealer draws nothing", bb.dealer().cardCount(), 2);
    CHECK_EQ("both split hands bust: net -200", bb.roundNet(), -200);

    g_setup = "P 8,8 / D 5,6; split; 6,6; hit 10 on hand 1 (bust), stand hand 2; dealer draws 10";
    BlackjackTable ob = table({N8, N5, N8, N6, N6, N6, T, T});
    ob.placeBet(100);
    ob.split();
    ob.hit();
    ob.stand();
    finishDealer(ob);
    CHECK_EQ("one split hand alive: dealer draws (3 cards, 21)",
             ob.dealer().cardCount() * 100 + ob.dealer().hand().total(), 321);

    g_setup = "P 10,6 / D 9,7; hit 5 -> 21";
    BlackjackTable a21 = table({T, N9, N6, N7, N5});
    a21.placeBet(100);
    a21.hit();
    CHECK_EQ("hand at 21 stands automatically -> DealerTurn", a21.state(), State::DealerTurn);
}

// =============================================================== hole card hidden
void testHoleCard() {
    g_setup = "P 2,3 / D 9,7; hit 2, hit 3";
    BlackjackTable t = table({N2, N9, N3, N7, N2, N3, T});
    CHECK("Betting: hole not revealed (no cards)", !t.holeCardRevealed());
    t.placeBet(100);
    CHECK("PlayerTurn after deal: hole hidden", !t.holeCardRevealed());
    t.hit();
    CHECK("PlayerTurn after hit 1: hole hidden", !t.holeCardRevealed());
    t.hit();
    CHECK("PlayerTurn after hit 2: hole hidden", !t.holeCardRevealed());
    t.stand();
    CHECK("DealerTurn before first step: hole hidden", !t.holeCardRevealed());
    t.dealerStep();
    CHECK("after first dealerStep: revealed", t.holeCardRevealed());
    finishDealer(t);
    CHECK("RoundOver: revealed", t.holeCardRevealed());
    t.nextRound();
    CHECK("next Betting: hidden again", !t.holeCardRevealed());
    t.placeBet(10);
    if (t.state() == State::PlayerTurn) CHECK("next round PlayerTurn: hidden", !t.holeCardRevealed());
    else CHECK("next round ended at once on a natural (revealed)", t.holeCardRevealed());

    g_setup = "P 8,8 / D 9,7; split; 2,3; double hand 1 (draw 10)";
    BlackjackTable s = table({N8, N9, N8, N7, N2, N3, T});
    s.placeBet(100);
    s.split();
    s.doubleDown();
    CHECK_EQ("double on split hand 1 moves to hand 2", s.activeHand(), static_cast<std::size_t>(1));
    CHECK("split + double, hand 2 still to play: hole hidden", !s.holeCardRevealed());
}

// =============================================================== every payout type
struct PayCase {
    std::string name;
    std::vector<Rank> stack;
    int bet;
    std::string actions;   // H, S, D, P
    Outcome outcome;       // outcome of hand 0
    int net;               // round net
};

void testPayouts() {
    const std::vector<PayCase> cases = {
        {"Win 1:1 (19 vs 17)", {T, T, N9, N7}, 100, "S", Outcome::Win, 100},
        {"Lose (17 vs 19)", {T, T, N7, N9}, 100, "S", Outcome::Lose, -100},
        {"Push (18 vs 18)", {T, T, N8, N8}, 100, "S", Outcome::Push, 0},
        {"DealerBust 1:1 (12 vs 10,6,10)", {T, T, N2, N6, T}, 100, "S", Outcome::DealerBust, 100},
        {"Bust (10,6,10)", {T, T, N6, N7, T}, 100, "H", Outcome::Bust, -100},
        {"Blackjack 3:2 (A,K vs 10,7)", {A, T, K, N7}, 100, "", Outcome::Blackjack, 150},
        {"Blackjack 3:2 on odd bet 25 -> +37", {A, T, K, N7}, 25, "", Outcome::Blackjack, 37},
        {"Dealer blackjack beats 20 (peek)", {T, A, T, K}, 100, "", Outcome::Lose, -100},
        {"Both blackjack push", {A, K, Q, A}, 100, "", Outcome::Push, 0},
        {"Double win (11 + 10 vs 18) +200", {N5, T, N6, N8, T}, 100, "D", Outcome::Win, 200},
        {"Double lose (11 + 2 vs 18) -200", {N5, T, N6, N8, N2}, 100, "D", Outcome::Lose, -200},
        {"Double vs dealer bust +200", {N5, T, N6, N6, N2, T}, 100, "D", Outcome::DealerBust, 200},
        {"Three-card 21 vs dealer three-card 21 push", {T, T, N6, N6, N5, N5}, 100, "H", Outcome::Push, 0},
        {"Player bust loses even if dealer would bust", {T, T, N6, N6, T, T}, 100, "H", Outcome::Bust, -100},
        {"Split: hand1 19 Win, hand2 15 Lose vs 18 -> net 0", {N9, T, N9, N8, T, N6}, 100, "PSS", Outcome::Win, 0},
        {"Split: both win vs dealer bust +200", {N8, T, N8, N6, T, T, T}, 100, "PSS", Outcome::DealerBust, 200},
        {"Split 10s: 10+A = 21 is Win (not blackjack) +100 each", {T, T, T, N7, A, A}, 100, "P", Outcome::Win, 200},
    };
    for (const PayCase& c : cases) {
        g_setup = "stack " + std::to_string(c.stack.size()) + " cards, bet " + std::to_string(c.bet) + ", actions '" +
                  c.actions + "'";
        BlackjackTable t = table(c.stack);
        t.placeBet(c.bet);
        for (char a : c.actions) {
            if (a == 'H') t.hit();
            if (a == 'S') t.stand();
            if (a == 'D') t.doubleDown();
            if (a == 'P') t.split();
        }
        finishDealer(t);
        const std::string got = t.results().empty() ? std::string("none")
                                                    : str(t.results()[0].outcome) + " net " + str(t.roundNet()) +
                                                          " bank " + str(t.bankroll());
        const std::string want = str(c.outcome) + " net " + str(c.net) + " bank " + str(1000 + c.net);
        report("payout: " + c.name, t.state() == State::RoundOver && got == want, want, got);
    }
}

// =============================================================== game over / play again
void testGameOver() {
    g_setup = "default table; lose 500 twice (P 10,7 / D 10,9 x2)";
    BlackjackTable t(5u);
    shoeOf(t).stackTop({T, T, N7, N9});
    t.placeBet(500);
    t.stand();
    finishDealer(t);
    t.nextRound();
    CHECK_EQ("after first 500 loss: Betting with 500", str(t.state()) + " " + str(t.bankroll()),
             std::string("Betting 500"));
    shoeOf(t).stackTop({T, T, N7, N9});
    t.clearBet();
    t.placeBet(500);
    t.stand();
    finishDealer(t);
    CHECK_EQ("bankroll 0 after second loss", t.bankroll(), 0);
    t.nextRound();
    CHECK_EQ("bankroll 0 -> GameOver", t.state(), State::GameOver);
    CHECK_EQ("GameOver: 312 cards, all in the shoe", shoeOf(t).totalCards(), 312);
    CHECK_EQ("GameOver: pending bet 0", t.pendingBet(), 0);
    CHECK("Play Again accepted", t.playAgain());
    CHECK_EQ("Play Again resets bankroll to 1000", t.bankroll(), 1000);
    CHECK_EQ("Play Again -> Betting, pending 0", str(t.state()) + " " + str(t.pendingBet()), std::string("Betting 0"));
    CHECK_EQ("Play Again keeps 312 cards", t.totalCardsAccounted(), 312);
    CHECK("Play Again: can bet again", t.placeBet(100));
    refused(t, "second playAgain mid-round", [](BlackjackTable& x) { return x.playAgain(); });

    g_setup = "bankroll 19; bet 10 lose -> 9";
    BlackjackTable n = table({T, T, N7, N9}, 19);
    n.placeBet(10);
    n.stand();
    finishDealer(n);
    n.nextRound();
    CHECK_EQ("bankroll 9 (< 10) -> GameOver", n.state(), State::GameOver);
    CHECK("Play Again resets to starting bankroll 19", n.playAgain() && n.bankroll() == 19);

    g_setup = "bankroll 20; bet 10 lose -> 10";
    BlackjackTable e = table({T, T, N7, N9}, 20);
    e.placeBet(10);
    e.stand();
    finishDealer(e);
    e.nextRound();
    CHECK_EQ("bankroll exactly 10 -> Betting (not game over)", e.state(), State::Betting);
    CHECK_EQ("re-offered bet 10", e.pendingBet(), 10);

    g_setup = "table constructed with bankroll 5";
    BlackjackTable z(1u, 5);
    CHECK_EQ("bankroll 5 at start -> GameOver immediately", z.state(), State::GameOver);
    refused(z, "playAgain when starting bankroll < 10", [](BlackjackTable& x) { return x.playAgain(); });
}

// =============================================================== reshuffle only between rounds
void testReshuffle() {
    g_setup = "seed 11; 300 rounds bet 10 + stand";
    BlackjackTable t(11u);
    int reshuffles = 0, midRoundGrowth = 0, flagEarly = 0, notFullAfter = 0, flagNotCleared = 0, rounds = 0;
    bool minShoeOk = true;
    for (int r = 0; r < 300; ++r) {
        if (t.state() == State::GameOver) t.playAgain();
        t.clearBet();
        int before = t.cardsInShoe();
        if (!t.placeBet(10)) break;
        if (t.reshuffledThisRound()) ++flagNotCleared;
        ++rounds;
        while (t.state() == State::PlayerTurn || t.state() == State::DealerTurn) {
            if (t.state() == State::PlayerTurn) t.stand(); else t.dealerStep();
            if (t.cardsInShoe() > before) ++midRoundGrowth;
            if (t.reshuffledThisRound()) ++flagEarly;
            before = t.cardsInShoe();
        }
        if (t.cardsInShoe() < 312 - Shoe::kReshuffleAt - 20) minShoeOk = false;
        t.nextRound();
        if (t.reshuffledThisRound()) {
            ++reshuffles;
            if (t.cardsInShoe() != 312) ++notFullAfter;
        }
    }
    CHECK_EQ("300 rounds played", rounds, 300);
    CHECK("reshuffle happened at least 3 times", reshuffles >= 3);
    CHECK_EQ("draw pile never grows during a round", midRoundGrowth, 0);
    CHECK_EQ("reshuffle flag never set during a round", flagEarly, 0);
    CHECK_EQ("after every reshuffle all 312 cards are in the draw pile", notFullAfter, 0);
    CHECK_EQ("reshuffle flag cleared by the next deal", flagNotCleared, 0);
    CHECK("shoe never ran far past 75% (no mid-round reshuffle needed)", minShoeOk);

    g_setup = "seed 12; deal until 234 dealt, check flag only at nextRound";
    BlackjackTable u(12u);
    while (shoeOf(u).cardsDealtSinceShuffle() < Shoe::kReshuffleAt) {
        if (u.state() == State::GameOver) u.playAgain();
        u.clearBet();
        u.placeBet(10);
        while (u.state() == State::PlayerTurn) u.stand();
        while (u.state() == State::DealerTurn) u.dealerStep();
        if (shoeOf(u).cardsDealtSinceShuffle() >= Shoe::kReshuffleAt) break;
        u.nextRound();
    }
    CHECK("75% dealt while still in RoundOver: no reshuffle yet",
          u.state() == State::RoundOver && !u.reshuffledThisRound() && u.cardsInShoe() <= 312 - Shoe::kReshuffleAt);
    u.nextRound();
    CHECK("nextRound reshuffles: flag set, 312 in draw pile",
          u.reshuffledThisRound() && u.cardsInShoe() == 312 && shoeOf(u).discardPileSize() == 0);
}

// =============================================================== random fuzz
bool legalEdge(State a, State b) {
    if (a == b) return true;
    switch (a) {
        case State::Betting: return b == State::PlayerTurn || b == State::RoundOver;
        case State::PlayerTurn: return b == State::DealerTurn;
        case State::DealerTurn: return b == State::RoundOver;
        case State::RoundOver: return b == State::Betting || b == State::GameOver;
        case State::GameOver: return b == State::Betting;
    }
    return false;
}

struct FuzzStats {
    long actions = 0, accepted = 0, refusedOk = 0;
    int rounds = 0, gameOvers = 0, splits = 0, doubles = 0, reshuffles = 0;
    int playAgains = 0, overDealtGameOvers = 0, playAgainReshuffles = 0, bettingEntries = 0;
    std::vector<std::string> errors;
};

void fuzz(unsigned seed, int targetRounds, FuzzStats& fs) {
    BlackjackTable t(seed);
    std::mt19937 rng(seed * 7919u + 1u);
    auto rnd = [&](int lo, int hi) { return std::uniform_int_distribution<int>(lo, hi)(rng); };
    int roundStartBank = t.bankroll();
    auto err = [&](const std::string& m) {
        if (fs.errors.size() < 10) fs.errors.push_back("seed " + std::to_string(seed) + ": " + m);
    };
    long guard = 0;
    while (fs.rounds < targetRounds && guard++ < 5000000) {
        const Snap before = snap(t);
        const int a = rnd(0, 11);
        bool can = false, did = false;
        int amount = 0;
        switch (a) {
            case 0: amount = rnd(-20, 700); can = t.canAddChips(amount); did = t.addChips(amount); break;
            case 1: can = t.canClearBet(); did = t.clearBet(); break;
            case 2: can = t.canDeal(); did = t.deal(); break;
            case 3: {
                amount = rnd(0, 3) == 0 ? rnd(-20, 700) : rnd(10, 60);
                can = before.st == State::Betting && amount >= 10 && amount <= t.maxBet();
                did = t.placeBet(amount);
                break;
            }
            case 4: can = t.canHit(); did = t.hit(); break;
            case 5: can = t.canStand(); did = t.stand(); break;
            case 6: can = t.canDoubleDown(); did = t.doubleDown(); break;
            case 7: can = t.canSplit(); did = t.split(); break;
            case 8: case 9:
                can = t.canDealerStep();
                if (can != (before.st == State::DealerTurn)) err("canDealerStep disagrees with state");
                did = t.dealerStep();
                break;
            case 10:
                can = t.canNextRound();
                if (can != (before.st == State::RoundOver)) err("canNextRound disagrees with state");
                did = t.nextRound();
                break;
            case 11:
                can = t.canPlayAgain();
                if (can != (before.st == State::GameOver)) err("canPlayAgain disagrees with state");
                did = t.playAgain();
                break;
        }
        ++fs.actions;
        const Snap after = snap(t);
        if (can != did) err("action " + std::to_string(a) + " can=" + str(can) + " did=" + str(did) + " in " + str(before.st));
        if (!did) {
            if (!(before == after)) err("refused action " + std::to_string(a) + " changed state in " + str(before.st));
            else ++fs.refusedOk;
        } else {
            ++fs.accepted;
            if (a == 6) ++fs.doubles;
            if (a == 7) ++fs.splits;
        }
        if (!legalEdge(before.st, after.st))
            err("illegal transition " + str(before.st) + " -> " + str(after.st) + " by action " + std::to_string(a));
        if (t.totalCardsAccounted() != 312) err("cards " + std::to_string(t.totalCardsAccounted()));
        if (shoeOf(t).totalCards() + t.player().cardCount() + t.dealer().cardCount() != 312) err("raw card count");
        if (t.bankroll() < 0) err("negative bankroll");
        if ((after.st == State::Betting || after.st == State::PlayerTurn) && t.holeCardRevealed())
            err("hole revealed in " + str(after.st));
        if (after.st == State::PlayerTurn || after.st == State::DealerTurn) {
            if (t.bankroll() + t.currentBet() != roundStartBank) err("chips not conserved mid-round");
        }
        if (before.st == State::Betting && after.st != State::Betting) {
            // a deal happened: roundStartBank is the bankroll before the bet
            roundStartBank = before.bank;
            if (before.shoe < after.shoe) err("draw pile grew on deal");
        }
        if (before.st != State::RoundOver && after.st == State::RoundOver) {
            ++fs.rounds;
            if (t.bankroll() != roundStartBank + t.roundNet()) err("bankroll != start + roundNet");
            int stake = 0;
            for (const auto& r : t.results()) {
                stake += r.bet;
                const int expect = Rules::payout(r.outcome, r.bet) - r.bet;
                if (r.net != expect) err("result net mismatch");
            }
            // stake = bets on the table before settling; for a deal that ended at once
            // (natural / peek) it is the amount just bet.
            const int expectedStake = before.st != State::Betting ? before.bet : (a == 3 ? amount : before.pend);
            if (stake != expectedStake) err("results bets != stake");
            if (!t.holeCardRevealed()) err("RoundOver with hole hidden");
            const Hand& d = t.dealer().hand();
            if (!t.player().allHandsBust() && !t.dealerHadBlackjack() && !t.player().hand(0).isBlackjack() &&
                d.total() < 17)
                err("dealer stood below 17");
            if (t.player().allHandsBust() && d.size() != 2) err("dealer drew although all hands bust");
            if (d.size() > 2) {
                Hand prefix;   // dealer hand before the last card drawn
                for (std::size_t i = 0; i + 1 < d.size(); ++i) prefix.add(d.card(i));
                if (prefix.total() >= 17) err("dealer drew a card while already at " + str(prefix.total()));
            }
        }
        if (before.st == State::RoundOver && after.st == State::Betting) {
            if (t.reshuffledThisRound()) {
                ++fs.reshuffles;
                if (t.cardsInShoe() != 312) err("reshuffle left cards out");
            }
            if (t.cardsInShoe() + shoeOf(t).discardPileSize() != 312) err("cards not all returned");
            roundStartBank = t.bankroll();
        }
        if (after.st == State::GameOver && before.st != State::GameOver) {
            ++fs.gameOvers;
            if (shoeOf(t).needsReshuffle()) ++fs.overDealtGameOvers;   // the iteration-2 bug scenario
            if (t.bankroll() >= 10) err("GameOver with bankroll >= 10");
        }
        if (before.st == State::GameOver && after.st == State::Betting) {
            ++fs.playAgains;
            if (t.reshuffledThisRound()) ++fs.playAgainReshuffles;
            if (t.bankroll() != 1000) err("Play Again did not reset to 1000");
            if (t.cardsInShoe() + shoeOf(t).discardPileSize() != 312) err("Play Again: cards not all in shoe");
            roundStartBank = 1000;
        }
        // Phase 2 iteration 2 invariant: a Betting phase never begins with a shoe that needs a reshuffle.
        if (after.st == State::Betting && before.st != State::Betting) {
            ++fs.bettingEntries;
            if (shoeOf(t).needsReshuffle() || t.cardsInShoe() <= 312 - Shoe::kReshuffleAt)
                err("Betting entered (from " + str(before.st) + ") with an over-dealt shoe: " +
                    std::to_string(t.cardsInShoe()) + " cards left");
        }
        if (before.st == State::RoundOver && after.st == State::Betting && t.bankroll() < 10)
            err("Betting with bankroll < 10");
    }
}

void testFuzz() {
    const unsigned seeds[] = {101u, 202u, 303u, 404u, 505u};
    FuzzStats total;
    for (unsigned s : seeds) {
        FuzzStats fs;
        g_setup = "seed " + std::to_string(s) + ", 2000 rounds, random legal+illegal actions";
        fuzz(s, 2000, fs);
        report("fuzz seed " + std::to_string(s) + ": invariants hold (312 cards, bankroll>=0, refused = no change, "
               "legal transitions, chips conserved, dealer rule, hole hidden)",
               fs.errors.empty() && fs.rounds == 2000, "2000 rounds, 0 violations",
               std::to_string(fs.rounds) + " rounds, " + std::to_string(fs.errors.size()) + " violations" +
                   (fs.errors.empty() ? "" : " first: " + fs.errors[0]) + "; actions " + std::to_string(fs.actions) +
                   ", accepted " + std::to_string(fs.accepted) + ", refused " + std::to_string(fs.refusedOk) +
                   ", splits " + std::to_string(fs.splits) + ", doubles " + std::to_string(fs.doubles) +
                   ", reshuffles " + std::to_string(fs.reshuffles) + ", game overs " + std::to_string(fs.gameOvers) +
                   ", play agains " + std::to_string(fs.playAgains) + " (" + std::to_string(fs.playAgainReshuffles) +
                   " reshuffled), over-dealt game overs " + std::to_string(fs.overDealtGameOvers) +
                   ", Betting entries checked " + std::to_string(fs.bettingEntries));
        total.playAgains += fs.playAgains;
        total.overDealtGameOvers += fs.overDealtGameOvers;
        total.playAgainReshuffles += fs.playAgainReshuffles;
        total.rounds += fs.rounds;
        total.actions += fs.actions;
        total.refusedOk += fs.refusedOk;
        total.splits += fs.splits;
        total.doubles += fs.doubles;
        total.gameOvers += fs.gameOvers;
        total.reshuffles += fs.reshuffles;
        for (auto& e : fs.errors) total.errors.push_back(e);
    }
    g_setup = "sum of the 5 fuzz seeds";
    CHECK_EQ("fuzz total rounds", total.rounds, 10000);
    CHECK("fuzz exercised splits, doubles, reshuffles and game overs",
          total.splits > 0 && total.doubles > 0 && total.reshuffles > 0 && total.gameOvers > 0);
    std::cout << "  fuzz totals: " << total.actions << " actions, " << total.refusedOk << " refused with no change, "
              << total.splits << " splits, " << total.doubles << " doubles, " << total.reshuffles << " reshuffles, "
              << total.gameOvers << " game overs, " << total.playAgains << " play agains ("
              << total.playAgainReshuffles << " reshuffled), " << total.overDealtGameOvers
              << " game overs reached with an over-dealt shoe\n";
    CHECK("fuzz reached GameOver with an over-dealt shoe and Play Again reshuffled it",
          total.overDealtGameOvers > 0 && total.playAgainReshuffles > 0);
}

// =============================================================== Phase 2, iteration 2
// Simulates `n` dealt cards without losing any: draw from the draw pile into the discard pile.
void simulateDealt(BlackjackTable& t, int n) {
    Shoe& s = t.shoeForTesting();
    for (int i = 0; i < n; ++i) s.discard({s.draw()});
}

// Table with starting bankroll 100 that is in GameOver after a 100-chip loss, with
// `dealtBefore` cards simulated as dealt before that round (the round deals 4 more).
BlackjackTable gameOverAfterDealt(int dealtBefore) {
    BlackjackTable t(21u, 100);
    simulateDealt(t, dealtBefore);
    t.shoeForTesting().stackTop({T, T, N7, N9});   // P 10,7 vs D 10,9: lose
    t.placeBet(100);
    t.stand();
    finishDealer(t);
    t.nextRound();
    return t;
}

void testPlayAgainReshuffle() {
    g_setup = "bankroll 100; 232 cards simulated dealt (draw->discard via shoeForTesting); P 10,7 / D 10,9 bet 100 "
              "lose -> 236 dealt; nextRound";
    BlackjackTable t = gameOverAfterDealt(232);
    CHECK_EQ("precondition: GameOver", t.state(), State::GameOver);
    CHECK_EQ("precondition: 236 dealt since shuffle (> 234)", t.shoeForTesting().cardsDealtSinceShuffle(), 236);
    CHECK("precondition: shoe needs a reshuffle at GameOver", t.shoeForTesting().needsReshuffle());
    CHECK_EQ("GameOver itself does not reshuffle (draw pile 76)", t.cardsInShoe(), 76);
    CHECK("playAgain accepted", t.playAgain());
    CHECK_EQ("Play Again -> Betting", t.state(), State::Betting);
    CHECK("Play Again from over-dealt shoe sets the reshuffle notice", t.reshuffledThisRound());
    CHECK_EQ("Play Again reshuffled: 312 cards in the draw pile", t.cardsInShoe(), 312);
    CHECK_EQ("Play Again reshuffled: discard pile empty", t.shoeForTesting().discardPileSize(), 0);
    CHECK("Play Again: shoe no longer needs a reshuffle", !t.shoeForTesting().needsReshuffle());
    CHECK_EQ("Play Again: bankroll reset to starting 100", t.bankroll(), 100);
    CHECK_EQ("Play Again: pending bet 0", t.pendingBet(), 0);
    CHECK("first round after Play Again: deal accepted", t.placeBet(10));
    CHECK("first round after Play Again: more than 78 cards in the shoe", t.cardsInShoe() > 78);
    CHECK_EQ("first round after Play Again: 308 cards in the shoe", t.cardsInShoe(), 308);
    CHECK("reshuffle notice cleared by the first deal", !t.reshuffledThisRound());
    CHECK_EQ("312 accounted in the first round after Play Again", t.totalCardsAccounted(), 312);

    g_setup = "bankroll 100; 10 cards simulated dealt; lose 100 -> 14 dealt; nextRound; playAgain";
    BlackjackTable u = gameOverAfterDealt(10);
    CHECK("playAgain accepted", u.playAgain());
    CHECK("Play Again from a fresh shoe: no reshuffle, no notice", !u.reshuffledThisRound());
    CHECK_EQ("Play Again from a fresh shoe: draw pile keeps 298", u.cardsInShoe(), 298);

    g_setup = "bankroll 100; 230 cards simulated dealt; lose 100 -> 234 dealt (exactly 75%); nextRound; playAgain";
    BlackjackTable e = gameOverAfterDealt(230);
    CHECK("exactly 234 dealt: Play Again reshuffles (>= 75%)", e.playAgain() && e.reshuffledThisRound() &&
                                                                    e.cardsInShoe() == 312);

    g_setup = "bankroll 1000 table; 231 simulated dealt; one bet-10 stand round (>= 4 cards -> >= 235 dealt); nextRound";
    BlackjackTable n(22u);
    simulateDealt(n, 231);
    n.placeBet(10);
    while (n.state() == State::PlayerTurn) n.stand();
    finishDealer(n);
    n.nextRound();
    CHECK("normal nextRound path still reshuffles at >= 75%", n.reshuffledThisRound() && n.cardsInShoe() == 312);
}

void testCanQueries() {
    // One table per state; each check runs the action on a COPY so every action sees the same state.
    struct Case { std::string name; BlackjackTable t; };
    std::vector<Case> cases;
    cases.push_back({"Betting (fresh)", BlackjackTable(31u)});
    {
        BlackjackTable p = table({T, N9, N6, N7});
        p.placeBet(100);
        cases.push_back({"PlayerTurn", p});
        p.stand();
        cases.push_back({"DealerTurn, hole hidden", p});
        p.dealerStep();
        cases.push_back({"DealerTurn, hole shown", p});
        finishDealer(p);
        cases.push_back({"RoundOver", p});
    }
    {
        BlackjackTable g = table({T, T, N7, N9}, 100);
        g.placeBet(100);
        g.stand();
        finishDealer(g);
        cases.push_back({"RoundOver, bankroll 0", g});
        g.nextRound();
        cases.push_back({"GameOver, starting bankroll 100", g});
    }
    cases.push_back({"GameOver, starting bankroll 5", BlackjackTable(31u, 5)});
    cases.push_back({"GameOver, starting bankroll 9", BlackjackTable(31u, 9)});

    for (Case& c : cases) {
        g_setup = c.name;
        const State s = c.t.state();
        BlackjackTable a = c.t, b = c.t, d = c.t;
        const bool cd = c.t.canDealerStep(), cn = c.t.canNextRound(), cp = c.t.canPlayAgain();
        const bool dd = a.dealerStep(), dn = b.nextRound(), dp = d.playAgain();
        report("canDealerStep() == dealerStep() result", cd == dd, str(dd), str(cd));
        report("canNextRound() == nextRound() result", cn == dn, str(dn), str(cn));
        report("canPlayAgain() == playAgain() result", cp == dp, str(dp), str(cp));
        const bool wantPA = s == State::GameOver && c.name.find("starting bankroll 100") != std::string::npos;
        report("canDealerStep() true only in DealerTurn", cd == (s == State::DealerTurn), str(s == State::DealerTurn),
               str(cd));
        report("canNextRound() true only in RoundOver", cn == (s == State::RoundOver), str(s == State::RoundOver),
               str(cn));
        report("canPlayAgain() true only in GameOver with starting bankroll >= 10", cp == wantPA, str(wantPA), str(cp));
    }

    g_setup = "table with starting bankroll 10";
    BlackjackTable ten(31u, 10);
    CHECK_EQ("starting bankroll 10 is playable (Betting)", ten.state(), State::Betting);
    CHECK("canPlayAgain false in Betting with starting 10", !ten.canPlayAgain());
}

void testUpCardText() {
    g_setup = "P 10,7 / D A,9 (A up, no blackjack)";
    BlackjackTable a = table({T, A, N7, N9});
    a.placeBet(100);
    CHECK_EQ("upCardText for an Ace", a.dealer().upCardText(), std::string("showing A"));
    std::ostringstream o;
    a.dealer().showHand(o);
    CHECK("console showHand uses it: '(showing A)' and '[?]'",
          o.str().find("(showing A)") != std::string::npos && o.str().find("[?]") != std::string::npos);

    const std::vector<std::pair<Rank, std::string>> tens = {{T, "10"}, {J, "J"}, {Q, "Q"}, {K, "K"}};
    for (const auto& r : tens) {
        g_setup = "P 9,7 / D " + r.second + ",8";
        BlackjackTable t = table({N9, r.first, N7, N8});
        t.placeBet(100);
        CHECK_EQ("upCardText for a " + r.second + " (10-value)", t.dealer().upCardText(), std::string("showing 10"));
    }
    g_setup = "P 9,7 / D 7,8";
    BlackjackTable s = table({N9, N7, N7, N8});
    s.placeBet(100);
    CHECK_EQ("upCardText for a 7", s.dealer().upCardText(), std::string("showing 7"));
    g_setup = "fresh table, dealer has no cards";
    BlackjackTable e(1u);
    CHECK_EQ("upCardText with no cards is empty (no crash)", e.dealer().upCardText(), std::string(""));
}

void testShoeSeam() {
    g_setup = "fresh table seed 41";
    BlackjackTable t(41u);
    CHECK("shoeForTesting returns the same shoe every call", &t.shoeForTesting() == &t.shoeForTesting());
    CHECK_EQ("shoeForTesting draw pile == cardsInShoe()", t.shoeForTesting().drawPileSize(), t.cardsInShoe());
    CHECK("stackTop through the seam succeeds", t.shoeForTesting().stackTop({N8, N3, N8, N4}));
    CHECK_EQ("312 still accounted after stacking", t.totalCardsAccounted(), 312);
    t.placeBet(50);
    CHECK("stacked cards are dealt: player 8,8",
          t.player().hand(0).card(0).rank() == N8 && t.player().hand(0).card(1).rank() == N8);
    CHECK_EQ("stacked cards are dealt: dealer up 3", t.dealer().upCardText(), std::string("showing 3"));
    CHECK("stacked pair can be split", t.canSplit());
    simulateDealt(t, 5);
    CHECK_EQ("draw+discard via seam keeps 312 accounted", t.totalCardsAccounted(), 312);
}

}  // namespace

int main() {
    guarded("state order", testStateOrder);
    guarded("refused actions", testRefusedActions);
    guarded("bet limits", testBetLimits);
    guarded("double/split", testDoubleSplit);
    guarded("peek", testPeek);
    guarded("dealer steps", testDealerSteps);
    guarded("hole card", testHoleCard);
    guarded("payouts", testPayouts);
    guarded("game over", testGameOver);
    guarded("reshuffle", testReshuffle);
    guarded("fuzz", testFuzz);
    // Phase 2, iteration 2 (appended so T001-T270 keep their IDs)
    guarded("play again reshuffle", testPlayAgainReshuffle);
    guarded("can queries", testCanQueries);
    guarded("upCardText", testUpCardText);
    guarded("shoeForTesting", testShoeSeam);
    std::cout << "\nSUMMARY: " << g_pass << " passed, " << g_fail << " failed, " << (g_pass + g_fail) << " total\n";
    return g_fail == 0 ? 0 : 1;
}
