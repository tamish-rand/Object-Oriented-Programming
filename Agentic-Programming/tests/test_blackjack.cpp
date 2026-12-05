// Unit / integration tests for the blackjack game (Tester agent).
// No external framework: CHECK / CHECK_EQ count passes and failures and print
// one line per check: "[PASS|FAIL] <id> <name> | expected: ... | actual: ...".
//
// Build (from Agentic-Programming/):
//   g++ -std=c++17 -Wall -Wextra -Isrc -o tests/run_tests tests/test_blackjack.cpp
//       src/Bettor.cpp src/Card.cpp src/Dealer.cpp src/Game.cpp src/Hand.cpp
//       src/InputHandler.cpp src/Participant.cpp src/Player.cpp src/Shoe.cpp

#include <exception>
#include <functional>
#include <iostream>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "Card.h"
#include "Dealer.h"
#include "Game.h"
#include "Hand.h"
#include "InputHandler.h"
#include "Player.h"
#include "Shoe.h"

namespace {

int g_pass = 0;
int g_fail = 0;
int g_id = 0;

template <typename T>
std::string str(const T& v) {
    std::ostringstream o;
    o << v;
    return o.str();
}
std::string str(bool v) { return v ? "true" : "false"; }
std::string str(const std::string& v) { return "\"" + v + "\""; }

void report(const std::string& name, bool ok, const std::string& expected, const std::string& actual) {
    ++g_id;
    if (ok) ++g_pass; else ++g_fail;
    std::cout << (ok ? "[PASS] " : "[FAIL] ") << "U" << (g_id < 10 ? "00" : g_id < 100 ? "0" : "")
              << g_id << " " << name << " | expected: " << expected << " | actual: " << actual << "\n";
}

#define CHECK(name, cond)                                                       \
    do {                                                                        \
        const bool c_ = static_cast<bool>(cond);                                \
        report((name), c_, "true", c_ ? "true" : "false");                      \
    } while (0)
#define CHECK_EQ(name, actual, expected)                                                \
    do {                                                                                \
        auto a_ = (actual);                                                             \
        auto e_ = (expected);                                                           \
        report((name), a_ == e_, str(e_), str(a_));                                     \
    } while (0)

// Runs a test body; an exception is a failure, not a crash of the test program.
void guarded(const std::string& group, const std::function<void()>& body) {
    try {
        body();
    } catch (const std::exception& e) {
        report(group + " threw an exception", false, "no exception", e.what());
    } catch (...) {
        report(group + " threw an exception", false, "no exception", "unknown");
    }
}

Hand makeHand(std::initializer_list<Rank> ranks, int bet = 0) {
    Hand h(bet);
    for (Rank r : ranks) h.add(Card(r, Suit::Spades));
    return h;
}

int count(const std::string& hay, const std::string& needle) {
    int n = 0;
    for (std::size_t p = hay.find(needle); p != std::string::npos; p = hay.find(needle, p + 1)) ++n;
    return n;
}
bool has(const std::string& hay, const std::string& needle) { return hay.find(needle) != std::string::npos; }

// A game fed from a stringstream (appendable) with captured output.
struct Rig {
    std::stringstream in;
    std::ostringstream out;
    Game g;
    explicit Rig(const std::string& input, unsigned seed = 1) : in(input), out(), g(in, out, seed) {}
    bool stack(const std::vector<Rank>& r) { return g.shoe().stackTop(r); }
    std::string text() const { return out.str(); }
};

// Checks that within every round, each "Dealer :" line before the reveal shows "[?]"
// and each one after the reveal does not. Returns an empty string if OK, else the bad line.
std::string holeCardDisciplineViolation(const std::string& output) {
    std::istringstream s(output);
    std::string line;
    bool hidden = true;
    while (std::getline(s, line)) {
        if (line.rfind("Bankroll:", 0) == 0 && hidden == false) hidden = true;   // new round header
        if (has(line, "Place your bet")) hidden = true;
        if (has(line, "Dealer reveals") || has(line, "Dealer has BLACKJACK") || has(line, "You have BLACKJACK"))
            hidden = false;
        if (has(line, "Dealer :")) {
            const bool q = has(line, "[?]");
            if (hidden && !q) return "early reveal: " + line;
            if (!hidden && q) return "still hidden after reveal: " + line;
        }
    }
    return "";
}

std::string dealerLineBeforeFirstPrompt(const std::string& output) {
    std::size_t end = output.find("Your move");
    std::string prefix = output.substr(0, end);
    std::size_t p = prefix.find("Dealer :");
    if (p == std::string::npos) return "";
    return prefix.substr(p, prefix.find('\n', p) - p);
}

// ======================================================================= tests

void testCards() {
    for (int r = 2; r <= 10; ++r) {
        Card c(static_cast<Rank>(r), Suit::Hearts);
        CHECK_EQ("Card value of " + std::to_string(r), c.value(), r);
    }
    CHECK_EQ("Card value J", Card(Rank::Jack, Suit::Clubs).value(), 10);
    CHECK_EQ("Card value Q", Card(Rank::Queen, Suit::Clubs).value(), 10);
    CHECK_EQ("Card value K", Card(Rank::King, Suit::Clubs).value(), 10);
    CHECK_EQ("Card value A (11 before hand adjustment)", Card(Rank::Ace, Suit::Clubs).value(), 11);
    CHECK("K is ten-value, A is not", Card(Rank::King, Suit::Clubs).isTenValue() && !Card(Rank::Ace, Suit::Clubs).isTenValue());
    CHECK_EQ("Card toString 10H", Card(Rank::Ten, Suit::Hearts).toString(), std::string("10H"));
    CHECK_EQ("Card toString AS", Card(Rank::Ace, Suit::Spades).toString(), std::string("AS"));
}

void testHands() {
    CHECK_EQ("Hand 10+7 = 17", makeHand({Rank::Ten, Rank::Seven}).total(), 17);
    CHECK_EQ("Hand A+6 = 17", makeHand({Rank::Ace, Rank::Six}).total(), 17);
    CHECK("Hand A+6 is soft", makeHand({Rank::Ace, Rank::Six}).isSoft());
    CHECK_EQ("Hand A+6 text 'soft 17'", makeHand({Rank::Ace, Rank::Six}).totalString(), std::string("soft 17"));
    CHECK_EQ("Hand A+A = 12 (soft)", makeHand({Rank::Ace, Rank::Ace}).total(), 12);
    CHECK_EQ("Hand A+A+9 = 21", makeHand({Rank::Ace, Rank::Ace, Rank::Nine}).total(), 21);
    CHECK_EQ("Hand A+A+A+A = 14", makeHand({Rank::Ace, Rank::Ace, Rank::Ace, Rank::Ace}).total(), 14);
    CHECK_EQ("Hand A+6+10 = 17 hard", makeHand({Rank::Ace, Rank::Six, Rank::Ten}).total(), 17);
    CHECK("Hand A+6+10 not soft", !makeHand({Rank::Ace, Rank::Six, Rank::Ten}).isSoft());
    CHECK_EQ("Hand A+6+10 text '17'", makeHand({Rank::Ace, Rank::Six, Rank::Ten}).totalString(), std::string("17"));
    CHECK_EQ("Hand 10+6+A+A = 18 hard", makeHand({Rank::Ten, Rank::Six, Rank::Ace, Rank::Ace}).total(), 18);
    CHECK_EQ("Hand A+9+A (soft 21)", makeHand({Rank::Ace, Rank::Nine, Rank::Ace}).total(), 21);
    CHECK_EQ("Hand 9+9+A+A+A = 21", makeHand({Rank::Nine, Rank::Nine, Rank::Ace, Rank::Ace, Rank::Ace}).total(), 21);
    CHECK_EQ("Hand K+Q+5 = 25", makeHand({Rank::King, Rank::Queen, Rank::Five}).total(), 25);
    CHECK("Hand K+Q+5 is bust", makeHand({Rank::King, Rank::Queen, Rank::Five}).isBust());
    CHECK("Hand K+Q+A = 21 not bust", !makeHand({Rank::King, Rank::Queen, Rank::Ace}).isBust());
    CHECK("Hand K+Q+2 bust text contains 'bust'", has(makeHand({Rank::King, Rank::Queen, Rank::Two}).totalString(), "bust"));
    CHECK("Hand A+K is blackjack", makeHand({Rank::Ace, Rank::King}).isBlackjack());
    CHECK("Hand 10+A is blackjack", makeHand({Rank::Ten, Rank::Ace}).isBlackjack());
    CHECK_EQ("Hand A+K text 'Blackjack!'", makeHand({Rank::Ace, Rank::King}).totalString(), std::string("Blackjack!"));
    CHECK("Hand 7+7+7 = 21 is NOT blackjack", !makeHand({Rank::Seven, Rank::Seven, Rank::Seven}).isBlackjack());
    CHECK("Hand A+5+5 = 21 is NOT blackjack", !makeHand({Rank::Ace, Rank::Five, Rank::Five}).isBlackjack());
    {
        Hand h(10);
        h.add(Card(Rank::Ace, Suit::Hearts));
        h.markFromSplit(true);
        h.add(Card(Rank::King, Suit::Hearts));
        CHECK("Split hand A+K is NOT blackjack", !h.isBlackjack());
        CHECK_EQ("Split hand A+K total 21", h.total(), 21);
        CHECK_EQ("Split hand A+K text is 'soft 21' (not Blackjack!)", h.totalString(), std::string("soft 21"));
    }
    CHECK("canSplit K+K", makeHand({Rank::King, Rank::King}).canSplit());
    CHECK("canSplit 8+8", makeHand({Rank::Eight, Rank::Eight}).canSplit());
    CHECK("cannot split K+Q", !makeHand({Rank::King, Rank::Queen}).canSplit());
    CHECK("cannot split 10+J", !makeHand({Rank::Ten, Rank::Jack}).canSplit());
    CHECK("cannot split three cards 8+8+8", !makeHand({Rank::Eight, Rank::Eight, Rank::Eight}).canSplit());
}

void testPayouts() {
    CHECK_EQ("payout Win bet 100 -> 200 returned", Game::payout(Outcome::Win, 100), 200);
    CHECK_EQ("payout DealerBust bet 100 -> 200", Game::payout(Outcome::DealerBust, 100), 200);
    CHECK_EQ("payout Lose bet 100 -> 0", Game::payout(Outcome::Lose, 100), 0);
    CHECK_EQ("payout Bust bet 100 -> 0", Game::payout(Outcome::Bust, 100), 0);
    CHECK_EQ("payout Push bet 100 -> 100", Game::payout(Outcome::Push, 100), 100);
    CHECK_EQ("payout Blackjack bet 10 -> 25 (net +15)", Game::payout(Outcome::Blackjack, 10), 25);
    CHECK_EQ("payout Blackjack bet 15 -> 37 (net +22, rounded down)", Game::payout(Outcome::Blackjack, 15), 37);
    CHECK_EQ("payout Blackjack bet 25 -> 62 (net +37)", Game::payout(Outcome::Blackjack, 25), 62);
    CHECK_EQ("payout Blackjack bet 500 -> 1250", Game::payout(Outcome::Blackjack, 500), 1250);
    CHECK_EQ("payout doubled bet 200 Win -> 400", Game::payout(Outcome::Win, 200), 400);

    const Hand bj = makeHand({Rank::Ace, Rank::King});
    const Hand bj2 = makeHand({Rank::Queen, Rank::Ace});
    const Hand three21 = makeHand({Rank::Seven, Rank::Seven, Rank::Seven});
    const Hand h20 = makeHand({Rank::King, Rank::Queen});
    const Hand h19 = makeHand({Rank::King, Rank::Nine});
    const Hand h17 = makeHand({Rank::King, Rank::Seven});
    const Hand bust = makeHand({Rank::King, Rank::Queen, Rank::Five});
    const Hand dbust = makeHand({Rank::King, Rank::Six, Rank::Nine});
    CHECK("evaluate player BJ vs dealer BJ = Push", Game::evaluate(bj, bj2) == Outcome::Push);
    CHECK("evaluate player BJ vs dealer 3-card 21 = Blackjack", Game::evaluate(bj, three21) == Outcome::Blackjack);
    CHECK("evaluate player 3-card 21 vs dealer BJ = Lose", Game::evaluate(three21, bj) == Outcome::Lose);
    CHECK("evaluate 20 vs 19 = Win", Game::evaluate(h20, h19) == Outcome::Win);
    CHECK("evaluate 17 vs 19 = Lose", Game::evaluate(h17, h19) == Outcome::Lose);
    CHECK("evaluate 19 vs 19 = Push", Game::evaluate(h19, h19) == Outcome::Push);
    CHECK("evaluate 17 vs dealer bust = DealerBust", Game::evaluate(h17, dbust) == Outcome::DealerBust);
    CHECK("evaluate player bust vs dealer bust = Bust (player loses)", Game::evaluate(bust, dbust) == Outcome::Bust);
    Hand split21(100);
    split21.add(Card(Rank::Ace, Suit::Clubs));
    split21.markFromSplit(true);
    split21.add(Card(Rank::King, Suit::Clubs));
    CHECK("evaluate split A+K vs 20 = Win (1:1, not Blackjack)", Game::evaluate(split21, h20) == Outcome::Win);
    CHECK_EQ("payout split A+K vs 20 bet 100 -> 200", Game::payout(Game::evaluate(split21, h20), 100), 200);
}

void testShoe() {
    Shoe s(42);
    CHECK_EQ("Fresh shoe has 312 cards", s.totalCards(), 312);
    CHECK_EQ("Fresh shoe draw pile 312", s.drawPileSize(), 312);
    {
        Shoe c(7);
        std::map<std::pair<int, int>, int> counts;
        for (int i = 0; i < 312; ++i) {
            Card k = c.draw();
            counts[{static_cast<int>(k.rank()), static_cast<int>(k.suit())}]++;
        }
        bool six = counts.size() == 52;
        for (auto& kv : counts) six = six && kv.second == 6;
        CHECK("Fresh shoe has each of 52 cards exactly 6 times", six);
    }
    {
        Shoe a(5), b(5), c(6);
        bool same = true, diff = false;
        for (int i = 0; i < 20; ++i) {
            Card x = a.draw(), y = b.draw(), z = c.draw();
            same = same && x == y;
            diff = diff || x != z;
        }
        CHECK("Same seed -> same order, different seed -> different order", same && diff);
    }
    {
        Shoe r(3);
        std::vector<Card> dealt;
        for (int i = 0; i < 233; ++i) dealt.push_back(r.draw());
        r.discard(dealt);
        CHECK("needsReshuffle false after 233 dealt", !r.needsReshuffle());
        r.discard({r.draw()});
        CHECK("needsReshuffle true after 234 dealt (75%)", r.needsReshuffle());
        r.reshuffle();
        CHECK_EQ("After reshuffle draw pile is 312", r.drawPileSize(), 312);
        CHECK_EQ("After reshuffle discard pile is 0", r.discardPileSize(), 0);
        CHECK("After reshuffle needsReshuffle false", !r.needsReshuffle());
    }
    {
        Shoe t(9);
        bool ok = t.stackTop({Rank::Ace, Rank::Two, Rank::King});
        Card c1 = t.draw(), c2 = t.draw(), c3 = t.draw();
        CHECK("stackTop places A,2,K in draw order",
              ok && c1.rank() == Rank::Ace && c2.rank() == Rank::Two && c3.rank() == Rank::King);
        CHECK_EQ("stackTop keeps 312 cards (309 + 3 drawn)", t.totalCards() + 3, 312);
    }
}

void testDealerRules() {
    {
        Shoe s(1);
        s.stackTop({Rank::Ace, Rank::Six, Rank::Five});
        Dealer d;
        d.hit(s); d.hit(s);
        int drawn = d.playTurn(s);
        CHECK_EQ("Dealer stands on soft 17 (A+6): draws 0", drawn, 0);
        CHECK_EQ("Dealer soft 17 total stays 17", d.hand().total(), 17);
    }
    {
        Shoe s(1);
        s.stackTop({Rank::Ten, Rank::Seven, Rank::Five});
        Dealer d;
        d.hit(s); d.hit(s);
        CHECK_EQ("Dealer stands on hard 17: draws 0", d.playTurn(s), 0);
    }
    {
        Shoe s(1);
        s.stackTop({Rank::Ten, Rank::Six, Rank::Five});
        Dealer d;
        d.hit(s); d.hit(s);
        int drawn = d.playTurn(s);
        CHECK_EQ("Dealer hits 16: draws 1", drawn, 1);
        CHECK_EQ("Dealer 16 + 5 = 21", d.hand().total(), 21);
    }
    {
        Shoe s(1);
        s.stackTop({Rank::Ace, Rank::Five, Rank::Ace});   // soft 16 -> hit -> soft 17
        Dealer d;
        d.hit(s); d.hit(s);
        int drawn = d.playTurn(s);
        CHECK("Dealer hits soft 16 then stands on soft 17", drawn == 1 && d.hand().total() == 17);
    }
    {
        Shoe s(1);
        Dealer d;
        s.stackTop({Rank::King, Rank::Ace});
        d.hit(s); d.hit(s);
        CHECK("Dealer hole hidden after deal", d.isHoleHidden());
        std::ostringstream o;
        d.showHand(o);
        CHECK("Dealer showHand hides hole as [?]", has(o.str(), "[?]") && !has(o.str(), "[A"));
        CHECK("Dealer peek detects K up + A hole blackjack", d.peekForBlackjack());
        CHECK("Peek does not reveal the hole card", d.isHoleHidden());
        d.revealHole();
        std::ostringstream o2;
        d.showHand(o2);
        CHECK("Dealer showHand after reveal shows hole card", !has(o2.str(), "[?]") && has(o2.str(), "[A"));
    }
    {
        Shoe s(1);
        Dealer d;
        s.stackTop({Rank::Nine, Rank::Seven});
        d.hit(s); d.hit(s);
        CHECK("Dealer peek false without blackjack (9+7)", !d.peekForBlackjack());
    }
    // Randomised draw-to-17 rule over many deals.
    bool ok = true;
    std::string bad;
    for (unsigned seed = 1; seed <= 2000 && ok; ++seed) {
        Shoe s(seed);
        Dealer d;
        d.hit(s); d.hit(s);
        d.playTurn(s);
        const Hand& h = d.hand();
        if (h.total() < 17) { ok = false; bad = "seed " + std::to_string(seed) + " stood below 17"; }
        if (h.size() > 2) {
            Hand before;
            for (std::size_t i = 0; i + 1 < h.size(); ++i) before.add(h.card(i));
            if (before.total() >= 17) { ok = false; bad = "seed " + std::to_string(seed) + " drew on 17+"; }
        }
    }
    report("Dealer draw-to-17 rule holds for 2000 random deals", ok, "never below 17, never draws on 17+",
           ok ? "held" : bad);
}

void testPlayerBettor() {
    {
        Player p(150);
        CHECK("placeBet rejects 0", !p.placeBet(0));
        CHECK("placeBet rejects negative", !p.placeBet(-5));
        CHECK("placeBet rejects more than bankroll", !p.placeBet(151));
        CHECK_EQ("bankroll unchanged after rejected bets", p.bankroll(), 150);
        CHECK("placeBet 100 accepted", p.placeBet(100));
        CHECK_EQ("bet deducted from bankroll", p.bankroll(), 50);
        Shoe s(1);
        s.stackTop({Rank::Eight, Rank::Eight, Rank::Two});
        p.hit(s); p.hit(s);
        CHECK("canDoubleDown false with 50 chips on a 100 bet", !p.canDoubleDown(0));
        CHECK("doubleDown refused without enough chips", !p.doubleDown(s, 0));
        CHECK("canSplit false with 50 chips on a 100 bet (8+8)", !p.canSplit(0));
        CHECK("split refused without enough chips", !p.split(s, 0));
        CHECK_EQ("bankroll still 50, never negative", p.bankroll(), 50);
        CHECK_EQ("still one hand of two cards", static_cast<int>(p.handCount() * 10 + p.hand().size()), 12);
    }
    {
        Player p(200);
        p.placeBet(100);
        Shoe s(1);
        s.stackTop({Rank::Eight, Rank::Eight, Rank::Two});
        p.hit(s); p.hit(s);
        CHECK("canDoubleDown true with exactly enough chips (100 for 100)", p.canDoubleDown(0));
        CHECK("canSplit true with exactly enough chips", p.canSplit(0));
        p.hit(s);
        CHECK("canDoubleDown false after third card", !p.canDoubleDown(0));
        CHECK("canSplit false after third card", !p.canSplit(0));
    }
    {
        Player p(1000);
        p.placeBet(100);
        Shoe s(1);
        s.stackTop({Rank::Ace, Rank::Ace, Rank::King, Rank::Ace});
        p.hit(s); p.hit(s);
        CHECK("split A+A succeeds", p.split(s, 0));
        CHECK_EQ("split A+A: two hands", static_cast<int>(p.handCount()), 2);
        CHECK("split aces: each hand exactly 2 cards", p.hand(0).size() == 2 && p.hand(1).size() == 2);
        CHECK("split aces: both hands finished (no hit)", p.hand(0).isFinished() && p.hand(1).isFinished());
        CHECK("split aces: hand 1 A+K is not blackjack", !p.hand(0).isBlackjack());
        CHECK("split aces: hand 2 A+A cannot be re-split", !p.canSplit(1));
        CHECK("split aces: no double on split aces", !p.canDoubleDown(0) && !p.canDoubleDown(1));
        CHECK_EQ("split aces: bankroll 1000-200 = 800", p.bankroll(), 800);
        CHECK("split aces: each hand has original bet 100", p.hand(0).bet() == 100 && p.hand(1).bet() == 100);
    }
    {
        Player p(1000);
        p.placeBet(100);
        Shoe s(1);
        s.stackTop({Rank::King, Rank::Queen});
        p.hit(s); p.hit(s);
        CHECK("K+Q cannot be split (needs identical rank)", !p.canSplit(0) && !p.split(s, 0));
    }
}

void testInputHandler() {
    CHECK_EQ("trim spaces/tabs", InputHandler::trim("  \t a b \r\n"), std::string("a b"));
    CHECK_EQ("trim empty", InputHandler::trim("   "), std::string(""));
    CHECK("parseWholeNumber '42' = 42", InputHandler::parseWholeNumber("42") == 42LL);
    CHECK("parseWholeNumber ' 42 ' = 42", InputHandler::parseWholeNumber(" 42 ") == 42LL);
    CHECK("parseWholeNumber '' = none", !InputHandler::parseWholeNumber(""));
    CHECK("parseWholeNumber '-5' = none", !InputHandler::parseWholeNumber("-5"));
    CHECK("parseWholeNumber '+5' = none", !InputHandler::parseWholeNumber("+5"));
    CHECK("parseWholeNumber '1.5' = none", !InputHandler::parseWholeNumber("1.5"));
    CHECK("parseWholeNumber '50abc' = none", !InputHandler::parseWholeNumber("50abc"));
    CHECK("parseWholeNumber '5 0' = none", !InputHandler::parseWholeNumber("5 0"));
    CHECK("parseWholeNumber huge 20 digits = none (no overflow)", !InputHandler::parseWholeNumber("99999999999999999999"));

    {
        std::istringstream in("abc\n\n-5\n0\n9\n501\n50abc\n99999999999999999999\n1.5\n 100 \n");
        std::ostringstream out;
        InputHandler ih(in, out);
        auto b = ih.readBet(10, 500);
        CHECK("readBet skips 9 bad inputs then returns 100", b && *b == 100);
        CHECK_EQ("readBet prompted 10 times", count(out.str(), "Place your bet"), 10);
        CHECK_EQ("readBet out-of-range message for 0, 9, 501, huge", count(out.str(), "Bet must be between"), 4);
    }
    {
        std::istringstream in("10\n");
        std::ostringstream out;
        InputHandler ih(in, out);
        auto b = ih.readBet(10, 10);
        CHECK("readBet accepts boundary 10 in [10,10]", b && *b == 10);
    }
    {
        std::istringstream in("301\n300\n");
        std::ostringstream out;
        InputHandler ih(in, out);
        auto b = ih.readBet(10, 300);
        CHECK("readBet rejects 301 when max is bankroll 300", b && *b == 300 && count(out.str(), "Bet must be") == 1);
    }
    {
        std::istringstream in("abc\n");
        std::ostringstream out;
        InputHandler ih(in, out);
        CHECK("readBet returns nullopt on EOF", !ih.readBet(10, 500));
    }
    {
        std::istringstream in("d\nP\nx\nhh\n\ns\n");
        std::ostringstream out;
        InputHandler ih(in, out);
        auto a = ih.readAction("HS");
        CHECK("readAction rejects d, P, x, hh, empty then accepts lowercase s -> 'S'", a && *a == 'S');
        CHECK("readAction gives double-specific message", has(out.str(), "can't double down"));
        CHECK("readAction gives split-specific message", has(out.str(), "can't split"));
    }
    {
        std::istringstream in("h\n");
        std::ostringstream out;
        InputHandler ih(in, out);
        auto a = ih.readAction("HSDP");
        CHECK("readAction lowercase h -> 'H'", a && *a == 'H');
    }
    {
        std::istringstream in("");
        std::ostringstream out;
        InputHandler ih(in, out);
        CHECK("readAction returns nullopt on EOF", !ih.readAction("HS"));
    }
    {
        std::istringstream in("maybe\nyes\ny\n");
        std::ostringstream out;
        InputHandler ih(in, out);
        auto r = ih.readPlayAgain();
        CHECK("readPlayAgain rejects 'maybe','yes' then y -> true", r && *r);
    }
    {
        std::istringstream in("q\n");
        std::ostringstream out;
        InputHandler ih(in, out);
        auto r = ih.readPlayAgain();
        CHECK("readPlayAgain q -> false", r && !*r);
    }
    {
        std::istringstream in("");
        std::ostringstream out;
        InputHandler ih(in, out);
        CHECK("readPlayAgain EOF -> nullopt", !ih.readPlayAgain());
    }
}

void testRounds() {
    using R = Rank;
    {   // G: simple win, hole card hidden until player's turn ends
        Rig r("100\nS\n");
        r.stack({R::Ten, R::Ten, R::Nine, R::Seven});
        bool cont = r.g.playRound();
        const std::string t = r.text();
        CHECK("Round win: playRound returns true", cont);
        CHECK_EQ("Round win 19 vs 17: bankroll 1100", r.g.player().bankroll(), 1100);
        CHECK("Round win: output 'You win (+100 chips)'", has(t, "You win (+100 chips)"));
        const std::string dl = dealerLineBeforeFirstPrompt(t);
        CHECK("Round win: dealer line before player acts shows [?] and not the 7", has(dl, "[?]") && !has(dl, "[7"));
        CHECK_EQ("Round win: hole-card discipline", holeCardDisciplineViolation(t), std::string(""));
        CHECK_EQ("Round win: 312 cards accounted", r.g.totalCardsAccounted(), 312);
        CHECK_EQ("Round win: all cards back in shoe between rounds", r.g.shoe().totalCards(), 312);
    }
    {
        Rig r("100\nS\n");
        r.stack({R::Ten, R::Ten, R::Seven, R::Nine});
        r.g.playRound();
        CHECK_EQ("Round loss 17 vs 19: bankroll 900", r.g.player().bankroll(), 900);
        CHECK("Round loss: output 'Dealer wins (-100 chips)'", has(r.text(), "Dealer wins (-100 chips)"));
    }
    {
        Rig r("100\nS\n");
        r.stack({R::Ten, R::Ten, R::Eight, R::Eight});
        r.g.playRound();
        CHECK_EQ("Round push 18 vs 18: bankroll 1000", r.g.player().bankroll(), 1000);
        CHECK("Round push: output 'Push'", has(r.text(), "Push - bet returned (+0 chips)"));
    }
    {
        Rig r("15\n");
        r.stack({R::Ace, R::Nine, R::King, R::Seven});
        bool cont = r.g.playRound();
        const std::string t = r.text();
        CHECK_EQ("Natural blackjack bet 15: bankroll 1022", r.g.player().bankroll(), 1022);
        CHECK("Natural blackjack: output '+22 chips'", has(t, "+22 chips"));
        CHECK("Natural blackjack: player takes no action (no 'Your move')", !has(t, "Your move"));
        CHECK("Natural blackjack: dealer does not draw", !has(t, "Dealer draws"));
        CHECK("Natural blackjack: playRound true", cont);
        CHECK_EQ("Natural blackjack: hole-card discipline", holeCardDisciplineViolation(t), std::string(""));
    }
    {
        Rig r("100\n");
        r.stack({R::Ace, R::Ten, R::King, R::Nine});   // dealer 10 up, no BJ; player BJ
        r.g.playRound();
        CHECK_EQ("Natural BJ vs dealer 10-up (no dealer BJ) bet 100: 1150", r.g.player().bankroll(), 1150);
    }
    {
        Rig r("100\n");
        r.stack({R::Ace, R::Ace, R::King, R::Queen});
        r.g.playRound();
        CHECK_EQ("Player BJ vs dealer BJ: push, bankroll 1000", r.g.player().bankroll(), 1000);
        CHECK("Player BJ vs dealer BJ: no action prompt", !has(r.text(), "Your move"));
    }
    {
        Rig r("100\n");
        r.stack({R::Ten, R::Ace, R::Nine, R::King});
        r.g.playRound();
        const std::string t = r.text();
        CHECK_EQ("Dealer peek A-up BJ: lose original bet, bankroll 900", r.g.player().bankroll(), 900);
        CHECK("Dealer peek A-up BJ: round ends, no player action", !has(t, "Your move"));
        CHECK("Dealer peek A-up BJ: announces dealer blackjack", has(t, "Dealer has BLACKJACK"));
        CHECK_EQ("Dealer peek: hole-card discipline", holeCardDisciplineViolation(t), std::string(""));
    }
    {
        Rig r("100\n");
        r.stack({R::Nine, R::King, R::Nine, R::Ace});
        r.g.playRound();
        CHECK_EQ("Dealer peek 10-up + A hole BJ: bankroll 900, no action",
                 r.g.player().bankroll() * 10 + (has(r.text(), "Your move") ? 1 : 0), 9000);
    }
    {
        Rig r("100\nS\n");
        r.stack({R::Ten, R::Ace, R::Eight, R::Six});
        r.g.playRound();
        const std::string t = r.text();
        // Iteration 2: Rule 1 says the peek is silent, so the "no blackjack" message was removed.
        CHECK("Dealer A-up no BJ: silent peek (no 'no blackjack' text), player is prompted",
              !has(t, "no blackjack") && has(t, "Your move"));
        CHECK("Dealer A-up no BJ: hole card not revealed by peek",
              holeCardDisciplineViolation(t).empty());
        CHECK("Dealer soft 17 in game: shows 'soft 17' and does not draw", has(t, "soft 17") && !has(t, "Dealer draws"));
        CHECK_EQ("Dealer soft 17 vs player 18: bankroll 1100", r.g.player().bankroll(), 1100);
    }
    {
        Rig r("100\nS\n");
        r.stack({R::Ten, R::Ten, R::Nine, R::Six, R::Five});
        r.g.playRound();
        CHECK("Dealer 16 hits in game: 'Dealer draws 1 card'", has(r.text(), "Dealer draws 1 card"));
        CHECK_EQ("Dealer 16+5=21 vs 19: bankroll 900", r.g.player().bankroll(), 900);
    }
    {
        Rig r("100\nS\n");
        r.stack({R::Ten, R::Ten, R::Eight, R::Seven});
        r.g.playRound();
        CHECK("Dealer hard 17 stands in game", !has(r.text(), "Dealer draws"));
        CHECK_EQ("Dealer hard 17 vs 18: bankroll 1100", r.g.player().bankroll(), 1100);
    }
    {
        Rig r("100\nS\n");
        r.stack({R::Ten, R::Ten, R::Seven, R::Six, R::King});
        r.g.playRound();
        CHECK("Dealer busts 16+K: 'Dealer busts - you win'", has(r.text(), "Dealer busts - you win (+100 chips)"));
        CHECK_EQ("Dealer bust: bankroll 1100", r.g.player().bankroll(), 1100);
    }
    {
        Rig r("100\nH\n");
        r.stack({R::Ten, R::Ten, R::Six, R::Six, R::King, R::Five});
        r.g.playRound();
        const std::string t = r.text();
        CHECK("Player bust: dealer does not draw", has(t, "dealer does not draw") && !has(t, "Dealer draws"));
        CHECK_EQ("Player bust: bankroll 900", r.g.player().bankroll(), 900);
        CHECK_EQ("Player bust: 312 cards", r.g.totalCardsAccounted(), 312);
    }
    {
        Rig r("100\nH\nH\n");
        r.stack({R::Two, R::Ten, R::Three, R::Seven, R::Six, R::Ace});   // 5 -> 11 -> soft? 2+3+6+A = 12
        r.g.playRound();
        // 2+3=5, +6=11, +A=12 (hard), then second H needs a card: whatever, just check sane end
        CHECK("Multiple hits allowed then round settles", has(r.text(), "Results:"));
    }
    {
        Rig r("100\nD\n");
        r.stack({R::Five, R::Ten, R::Six, R::Seven, R::Ten});
        r.g.playRound();
        const std::string t = r.text();
        CHECK_EQ("Double win 21 vs 17: bankroll 1200", r.g.player().bankroll(), 1200);
        CHECK("Double: output 'bet is now 200'", has(t, "bet is now 200"));
        CHECK_EQ("Double: exactly one action prompt (stands after one card)", count(t, "Your move"), 1);
    }
    {
        Rig r("100\nD\n");
        r.stack({R::Five, R::Ten, R::Six, R::Nine, R::Two});
        r.g.playRound();
        CHECK_EQ("Double loss 13 vs 19: bankroll 800", r.g.player().bankroll(), 800);
    }
    {
        Rig r("100\nD\n");
        r.stack({R::Ten, R::Ten, R::Six, R::Seven, R::King});
        r.g.playRound();
        CHECK_EQ("Double bust 26: bankroll 800, dealer does not draw",
                 r.g.player().bankroll() * 10 + (has(r.text(), "Dealer draws") ? 1 : 0), 8000);
    }
    {
        Rig r("100\nH\nD\nS\n");
        r.stack({R::Five, R::Ten, R::Three, R::Seven, R::Two});
        r.g.playRound();
        const std::string t = r.text();
        CHECK("Double after hit rejected with message", has(t, "can't double down"));
        CHECK_EQ("Double after hit: bet not doubled, 10 vs 17 -> 900", r.g.player().bankroll(), 900);
    }
    {   // lose 500, then bet 300 with 500 left -> 200 left: D and P not allowed
        Rig r("500\nS\n300\nD\nP\nS\n");
        r.stack({R::Ten, R::Ten, R::Seven, R::Nine});
        r.g.playRound();
        CHECK_EQ("Setup: lose 500 -> 500", r.g.player().bankroll(), 500);
        r.stack({R::Eight, R::Ten, R::Eight, R::Seven});
        r.g.playRound();
        const std::string t = r.text();
        CHECK("Double refused without enough chips (game)", has(t, "can't double down"));
        CHECK("Split refused without enough chips (game)", has(t, "can't split"));
        CHECK_EQ("No double/split happened: 16 vs 17 loses 300 -> 200", r.g.player().bankroll(), 200);
    }
    {
        Rig r("100\nP\nS\nS\n");
        r.stack({R::King, R::Ten, R::King, R::Seven, R::Nine, R::Eight});
        r.g.playRound();
        const std::string t = r.text();
        CHECK("Split K+K: two hands played", has(t, "Hand 2"));
        CHECK_EQ("Split K+K 19 & 18 vs 17: bankroll 1200", r.g.player().bankroll(), 1200);
        CHECK("Split K+K: round total +200", has(t, "Round total: +200 chips"));
        CHECK_EQ("Split: hole-card discipline", holeCardDisciplineViolation(t), std::string(""));
        CHECK_EQ("Split: 312 cards", r.g.totalCardsAccounted(), 312);
    }
    {
        Rig r("100\nP\nS\n");
        r.stack({R::King, R::Ten, R::Queen, R::Seven});
        r.g.playRound();
        CHECK("Split K+Q rejected", has(r.text(), "can't split"));
        CHECK_EQ("Split K+Q: plays as one hand 20 vs 17 -> 1100", r.g.player().bankroll(), 1100);
    }
    {
        Rig r("100\nP\nP\nS\nS\n");
        r.stack({R::Eight, R::Ten, R::Eight, R::Seven, R::Eight, R::Three});
        r.g.playRound();
        const std::string t = r.text();
        CHECK("Re-split 8+8 after split rejected (once per round)", has(t, "can't split"));
        CHECK_EQ("Re-split rejected: two hands only, 16 & 11 vs 17 -> 800", r.g.player().bankroll(), 800);
    }
    {
        Rig r("100\nP\n");
        r.stack({R::Ace, R::Ten, R::Ace, R::Seven, R::King, R::Five});
        r.g.playRound();
        const std::string t = r.text();
        CHECK_EQ("Split aces: only one prompt (no actions after split)", count(t, "Your move"), 1);
        CHECK("Split aces: hand 1 A+K pays 1:1 (+100), not 3:2", has(t, "Hand 1: You win (+100 chips)"));
        CHECK("Split aces: hand 2 soft 16 loses", has(t, "Hand 2: Dealer wins (-100 chips)"));
        CHECK_EQ("Split aces: bankroll 1000", r.g.player().bankroll(), 1000);
    }
    {
        Rig r("100\nP\nS\n");
        r.stack({R::Ten, R::Nine, R::Ten, R::Eight, R::Ace, R::Nine});
        r.g.playRound();
        const std::string t = r.text();
        CHECK("Split 10s, hand 1 gets A = 21 auto-stands, paid 1:1", has(t, "Hand 1: You win (+100 chips)"));
        CHECK_EQ("Split 10s: 21 & 19 vs 17 -> 1200", r.g.player().bankroll(), 1200);
    }
    {
        Rig r("100\nP\nD\nS\n");
        r.stack({R::Eight, R::Ten, R::Eight, R::Seven, R::Three, R::Ten, R::Ten});
        r.g.playRound();
        const std::string t = r.text();
        CHECK("Double after split (non-aces) allowed", has(t, "bet is now 200"));
        CHECK_EQ("Double after split: 21(200) & 18(100) vs 17 -> 1300", r.g.player().bankroll(), 1300);
    }
    {
        Rig r("100\nP\n");
        r.stack({R::Ace, R::Ten, R::Ace, R::Ace});   // dealer 10 up, hole A -> dealer BJ peek
        r.g.playRound();
        CHECK("Pair of aces vs dealer BJ: no split possible, lose 100 only",
              r.g.player().bankroll() == 900 && !has(r.text(), "Split into"));
    }
}

void testEofAndGameOver() {
    using R = Rank;
    {
        Rig r("");
        bool cont = r.g.playRound();
        CHECK("EOF at bet prompt: playRound returns false", !cont);
        CHECK_EQ("EOF at bet prompt: bankroll 1000", r.g.player().bankroll(), 1000);
        CHECK_EQ("EOF at bet prompt: no cards dealt (draw pile 312)", r.g.shoe().drawPileSize(), 312);
    }
    {
        Rig r("100\n");
        r.stack({R::Ten, R::Ten, R::Six, R::Seven});
        bool cont = r.g.playRound();
        CHECK("EOF at action prompt: playRound returns false", !cont);
        CHECK_EQ("EOF at action: stands, 16 vs 17 -> 900", r.g.player().bankroll(), 900);
        CHECK_EQ("EOF at action: 312 cards", r.g.totalCardsAccounted(), 312);
    }
    {
        Rig r("100\nP\n");
        r.stack({R::Eight, R::Ten, R::Eight, R::Seven, R::Ten, R::Ten});
        bool cont = r.g.playRound();
        CHECK("EOF mid split: both hands stand, settles 18 & 18 vs 17 -> 1200",
              !cont && r.g.player().bankroll() == 1200);
    }
    {
        Rig r("100\nS\n");
        r.stack({R::Ten, R::Ten, R::Nine, R::Seven});
        int fin = r.g.run();
        CHECK("run(): EOF at play-again quits cleanly", fin == 1100 && has(r.text(), "Final bankroll: 1100"));
    }
    {
        Rig r("100\nS\nq\n");
        r.stack({R::Ten, R::Ten, R::Nine, R::Seven});
        r.g.run();
        CHECK("run(): Q quits", has(r.text(), "Final bankroll: 1100") && count(r.text(), "Place your bet") == 1);
    }
    {
        Rig r("500\nS\n495\nS\nY\n");
        r.stack({R::Ten, R::Ten, R::Seven, R::Nine});
        r.g.playRound();
        r.stack({R::Ten, R::Ten, R::Seven, R::Nine});
        int fin = r.g.run();
        const std::string t = r.text();
        CHECK_EQ("Game over: bankroll 5 after losing 500 then 495", fin, 5);
        CHECK("Game over: prints GAME OVER", has(t, "GAME OVER"));
        CHECK("Game over: no play-again prompt once under 10 chips", !has(t, "Play another round"));
    }
    {
        Rig r("500\nS\n490\nS\n");
        r.stack({R::Ten, R::Ten, R::Seven, R::Nine});
        r.g.playRound();
        r.stack({R::Ten, R::Ten, R::Seven, R::Nine});
        r.g.playRound();
        r.g.run();
        const std::string t = r.text();
        CHECK("Exactly 10 chips is not game over: asks bet (10-10)", has(t, "Place your bet (10-10)") && !has(t, "GAME OVER"));
    }
    {
        Rig r("500\nS\n300\nS\n");
        r.stack({R::Ten, R::Ten, R::Seven, R::Nine});
        r.g.playRound();
        CHECK("Max bet clamps to bankroll: prompt shows (10-500) at 500", has(r.text(), "Place your bet (10-500)"));
    }
}

// Random sessions: many rounds with random (often illegal) actions, splits and doubles.
void testLongSessions() {
    int rounds = 0, reshuffles = 0, splits = 0, doubles = 0;
    bool neverNegative = true, conserved = true, reshuffleOk = true, discipline = true, noThrow = true;
    std::string firstProblem;
    std::mt19937 pick(12345);
    const char acts[] = {'H', 'S', 'D', 'P', 'h', 's', 'd', 'p', 'x'};
    for (unsigned seed = 1; seed <= 30; ++seed) {
        std::stringstream in;
        std::ostringstream out;
        Game g(in, out, seed);
        for (int i = 0; i < 400; ++i) {
            if (g.player().bankroll() < Game::kMinBet) break;
            const int dealtBefore = g.shoe().cardsDealtSinceShuffle();
            const int maxBet = std::min(Game::kMaxBet, g.player().bankroll());
            // Mostly small bets (long sessions, many reshuffles); every 7th round a random bet up to the max.
            const int span = (i % 7 == 0) ? (maxBet - Game::kMinBet + 1) : std::min(41, maxBet - Game::kMinBet + 1);
            const int bet = Game::kMinBet + static_cast<int>(pick() % static_cast<unsigned>(span));
            in.clear();
            in.str("");
            std::string script = std::to_string(bet) + "\n";
            for (int k = 0; k < 12; ++k) script += std::string(1, acts[pick() % 9]) + "\n";
            for (int k = 0; k < 30; ++k) script += "S\n";
            in.str(script);
            const std::size_t before = out.str().size();
            try {
                g.playRound();
            } catch (const std::exception& e) {
                noThrow = false;
                if (firstProblem.empty()) firstProblem = std::string("exception: ") + e.what();
                break;
            }
            ++rounds;
            const std::string t = out.str().substr(before);
            const bool resh = has(t, "reshuffling");
            if (resh) ++reshuffles;
            if (has(t, "Split into")) ++splits;
            if (has(t, "Doubled down")) ++doubles;
            if (resh != (dealtBefore >= Shoe::kReshuffleAt)) {
                reshuffleOk = false;
                if (firstProblem.empty()) firstProblem = "reshuffle at dealt=" + std::to_string(dealtBefore);
            }
            if (resh && t.find("reshuffling") > t.find("Place your bet")) reshuffleOk = false;
            if (g.player().bankroll() < 0) neverNegative = false;
            if (g.totalCardsAccounted() != 312 || g.shoe().totalCards() != 312) {
                conserved = false;
                if (firstProblem.empty()) firstProblem = "cards = " + std::to_string(g.totalCardsAccounted());
            }
            std::string v = holeCardDisciplineViolation(t);
            if (!v.empty()) {
                discipline = false;
                if (firstProblem.empty()) firstProblem = v;
            }
        }
        // After the session every card must be unique x6: reshuffle and draw all.
        g.shoe().reshuffle();
        std::map<std::pair<int, int>, int> counts;
        for (int i = 0; i < 312; ++i) {
            Card c = g.shoe().draw();
            counts[{static_cast<int>(c.rank()), static_cast<int>(c.suit())}]++;
        }
        bool six = counts.size() == 52;
        for (auto& kv : counts) six = six && kv.second == 6;
        if (!six) {
            conserved = false;
            if (firstProblem.empty()) firstProblem = "duplicate/missing card after seed " + std::to_string(seed);
        }
    }
    const std::string stats = std::to_string(rounds) + " rounds, " + std::to_string(splits) + " splits, " +
                              std::to_string(doubles) + " doubles, " + std::to_string(reshuffles) + " reshuffles";
    report("Long sessions: no exception / shoe never runs out (" + stats + ")", noThrow, "no exception",
           noThrow ? "none" : firstProblem);
    report("Long sessions: bankroll never negative", neverNegative, "true", str(neverNegative));
    report("Long sessions: 312 cards after every round, each card exactly 6x at end", conserved, "true",
           conserved ? "true" : firstProblem);
    report("Long sessions: reshuffle only at round start and only when >=234 dealt", reshuffleOk, "true",
           reshuffleOk ? "true" : firstProblem);
    report("Long sessions: hole card hidden until reveal in every round", discipline, "true",
           discipline ? "true" : firstProblem);
    report("Long sessions: splits, doubles and reshuffles all exercised", splits > 0 && doubles > 0 && reshuffles > 0,
           "all > 0", stats);
}

}  // namespace

// Iteration 2: tests for the Developer's fixes (appended so iteration 1 IDs stay stable).
void testIteration2() {
    using R = Rank;
    // Fix 6: leading zeros
    CHECK("it2 parseWholeNumber '0000000050' = 50", InputHandler::parseWholeNumber("0000000050") == 50LL);
    CHECK("it2 parseWholeNumber '000' = 0", InputHandler::parseWholeNumber("000") == 0LL);
    CHECK("it2 parseWholeNumber '0' = 0", InputHandler::parseWholeNumber("0") == 0LL);
    CHECK("it2 parseWholeNumber 30-digit zero-padded 50 = 50",
          InputHandler::parseWholeNumber(std::string(28, '0') + "50") == 50LL);
    CHECK("it2 parseWholeNumber '000999999999' = 999999999 (9 significant digits)",
          InputHandler::parseWholeNumber("000999999999") == 999999999LL);
    CHECK("it2 parseWholeNumber '1000000000' (10 significant digits) = none",
          !InputHandler::parseWholeNumber("1000000000"));
    CHECK("it2 parseWholeNumber '1' + 20 zeros = none", !InputHandler::parseWholeNumber("1" + std::string(20, '0')));
    CHECK("it2 parseWholeNumber 99999999999999999999 still none",
          !InputHandler::parseWholeNumber("99999999999999999999"));
    CHECK("it2 parseWholeNumber '-050' still none", !InputHandler::parseWholeNumber("-050"));
    CHECK("it2 parseWholeNumber '0050abc' still none", !InputHandler::parseWholeNumber("0050abc"));
    {
        std::istringstream in("000\n0000000005\n0000000050\n");
        std::ostringstream out;
        InputHandler ih(in, out);
        auto b = ih.readBet(10, 500);
        CHECK("it2 readBet rejects 000 and 0000000005 (range), accepts 0000000050 -> 50",
              b && *b == 50 && count(out.str(), "Bet must be between") == 2);
    }
    // Fix 2: hit() refuses finished / doubled / split-ace / bust hands without moving a card
    {
        Shoe s(1);
        Player p(1000);
        p.placeBet(100);
        s.stackTop({R::Five, R::Six, R::Ten, R::King});
        p.hit(s); p.hit(s);
        p.doubleDown(s, 0);
        const int before = s.totalCards() + p.cardCount();
        const bool r = p.hit(s, 0);
        CHECK("it2 hit() refused on a doubled hand", !r);
        CHECK_EQ("it2 doubled hand still 3 cards", static_cast<int>(p.hand(0).size()), 3);
        CHECK_EQ("it2 312 cards unchanged after refused hit (doubled)", s.totalCards() + p.cardCount(), before);
        CHECK_EQ("it2 312 total (doubled)", before, 312);
    }
    {
        Shoe s(1);
        Player p(1000);
        p.placeBet(100);
        s.stackTop({R::Ace, R::Ace, R::King, R::Five});
        p.hit(s); p.hit(s);
        p.split(s, 0);
        const int drawBefore = s.drawPileSize();
        const bool r0 = p.hit(s, 0), r1 = p.hit(s, 1);
        CHECK("it2 hit() refused on both split-ace hands", !r0 && !r1);
        CHECK("it2 split-ace hands still 2 cards each", p.hand(0).size() == 2 && p.hand(1).size() == 2);
        CHECK_EQ("it2 draw pile unchanged after refused hits (split aces)", s.drawPileSize(), drawBefore);
        CHECK_EQ("it2 312 total (split aces)", s.totalCards() + p.cardCount(), 312);
    }
    {
        Shoe s(1);
        Player p(1000);
        p.placeBet(100);
        s.stackTop({R::Ten, R::King, R::Five});
        p.hit(s); p.hit(s); p.hit(s);   // 25, bust (hand not marked finished)
        const int drawBefore = s.drawPileSize();
        const bool r = p.hit(s, 0);
        CHECK("it2 hit() refused on a bust hand", !r && p.hand(0).size() == 3);
        CHECK_EQ("it2 draw pile unchanged after refused hit (bust)", s.drawPileSize(), drawBefore);
        CHECK_EQ("it2 312 total (bust)", s.totalCards() + p.cardCount(), 312);
    }
    {
        Shoe s(1);
        Player p(1000);
        p.placeBet(100);
        s.stackTop({R::Ten, R::Two});
        p.hit(s); p.hit(s);
        p.stand(0);
        CHECK("it2 hit() refused on a stood hand", !p.hit(s, 0) && p.hand(0).size() == 2);
        bool threw = false, r = true;
        try { r = p.hit(s, 5); } catch (...) { threw = true; }
        CHECK("it2 hit() with invalid hand index returns false (no throw)", !threw && !r);
        CHECK_EQ("it2 312 total (stood / invalid index)", s.totalCards() + p.cardCount(), 312);
    }
    {
        Shoe s(1);
        Player p(1000);
        p.placeBet(100);
        s.stackTop({R::Two, R::Three});
        p.hit(s);
        CHECK("it2 hit() still allowed on a normal hand", p.hit(s, 0) && p.hand(0).size() == 2);
    }
    // Fix 1: playRound() with fewer than 10 chips
    {
        Rig r("500\nS\n495\nS\n100\n");
        r.stack({R::Ten, R::Ten, R::Seven, R::Nine});
        r.g.playRound();
        r.stack({R::Ten, R::Ten, R::Seven, R::Nine});
        r.g.playRound();
        CHECK_EQ("it2 setup: bankroll 5", r.g.player().bankroll(), 5);
        const std::size_t before = r.text().size();
        const int drawBefore = r.g.shoe().drawPileSize();
        const bool cont = r.g.playRound();
        const std::string t = r.text().substr(before);
        CHECK("it2 playRound() with 5 chips returns false", !cont);
        CHECK("it2 playRound() with 5 chips prints no bet prompt", !has(t, "Place your bet"));
        CHECK("it2 playRound() with 5 chips deals nothing",
              r.g.shoe().drawPileSize() == drawBefore && r.g.totalCardsAccounted() == 312);
        CHECK_EQ("it2 playRound() with 5 chips: bankroll unchanged", r.g.player().bankroll(), 5);
        std::string rest;
        std::getline(r.in, rest);
        CHECK_EQ("it2 playRound() with 5 chips consumed no input", rest, std::string("100"));
    }
    // Fix 4: single doubled hand label
    {
        Rig r("100\nD\n");
        r.stack({R::Five, R::Ten, R::Six, R::Seven, R::Ten});
        r.g.playRound();
        CHECK("it2 single doubled hand shows 'bet 200 (doubled)'", has(r.text(), "bet 200 (doubled)"));
    }
    {
        Rig r("100\nS\n");
        r.stack({R::Ten, R::Ten, R::Nine, R::Seven});
        r.g.playRound();
        CHECK("it2 non-doubled hand has no '(doubled)' label", !has(r.text(), "(doubled)"));
    }
    // Fix 3: silent peek with 10-up as well
    {
        Rig r("100\nS\n");
        r.stack({R::Ten, R::King, R::Eight, R::Seven});
        r.g.playRound();
        const std::string t = r.text();
        CHECK("it2 dealer 10-up no BJ: silent peek, player prompted, hole hidden",
              !has(t, "no blackjack") && !has(t, "checks the hole") && has(t, "Your move") &&
              holeCardDisciplineViolation(t).empty());
        CHECK_EQ("it2 dealer 10-up 17 vs 18: bankroll 1100", r.g.player().bankroll(), 1100);
    }
}

int main() {
    guarded("cards", testCards);
    guarded("hands", testHands);
    guarded("payouts", testPayouts);
    guarded("shoe", testShoe);
    guarded("dealer", testDealerRules);
    guarded("player", testPlayerBettor);
    guarded("input", testInputHandler);
    guarded("rounds", testRounds);
    guarded("eof/gameover", testEofAndGameOver);
    guarded("long sessions", testLongSessions);
    guarded("iteration 2", testIteration2);
    std::cout << "\nSUMMARY: " << g_pass << " passed, " << g_fail << " failed, " << (g_pass + g_fail) << " total\n";
    return g_fail == 0 ? 0 : 1;
}
