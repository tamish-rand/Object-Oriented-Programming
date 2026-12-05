#include "TableView.h"

#include <cctype>
#include <string>

namespace {
using State = BlackjackTable::State;

const Color kFeltTop = {22, 112, 62, 255};
const Color kFeltBottom = {9, 66, 36, 255};
const Color kGold = {240, 205, 110, 255};
const Color kFaintGold = {240, 215, 140, 110};
const Color kPanel = {0, 0, 0, 120};
const Color kWin = {40, 170, 80, 255};
const Color kLose = {190, 45, 50, 255};
const Color kPush = {110, 120, 130, 255};
const Color kBlackjack = {225, 170, 30, 255};

constexpr float kCardOffset = 52.0f;        // horizontal fan offset, single hand
constexpr float kSplitCardOffset = 38.0f;   // tighter fan when two hands share the row
constexpr float kDealerY = 70.0f;
constexpr float kPlayerY = 378.0f;

void centeredText(const std::string& s, float cx, float y, int size, Color c) {
    const int w = MeasureText(s.c_str(), size);
    DrawText(s.c_str(), static_cast<int>(cx) - w / 2, static_cast<int>(y), size, c);
}

constexpr float kPillPad = 28.0f;   // horizontal padding inside a pill
constexpr float kPillGap = 10.0f;   // space between two pills on the same row

float pillWidth(const std::string& s, int size) {
    return static_cast<float>(MeasureText(s.c_str(), size)) + kPillPad;
}

// Rounded "pill" label centred at (cx, y-top).
void pill(const std::string& s, float cx, float y, int size, Color bg, Color fg) {
    const int w = MeasureText(s.c_str(), size);
    const float pw = static_cast<float>(w) + kPillPad, ph = static_cast<float>(size) + 12.0f;
    DrawRectangleRounded(Rectangle{cx - pw / 2, y, pw, ph}, 0.5f, 8, bg);
    DrawText(s.c_str(), static_cast<int>(cx) - w / 2, static_cast<int>(y + 6), size, fg);
}

// Hand total label: the model's own Hand::totalString() ("soft 17", "bust 23",
// "Blackjack!", "17"); bust and blackjack are upper-cased so they stand out as labels.
std::string handLabel(const Hand& h) {
    std::string s = h.totalString();
    if (h.isBust() || h.isBlackjack()) {
        for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return s;
}

float rowWidth(std::size_t n, float offset) {
    return n == 0 ? 0.0f : CardRenderer::kWidth + static_cast<float>(n - 1) * offset;
}

// Fan offset that keeps a row of n cards within maxRowWidth: the normal offset for
// short hands, shrinking for long ones so rows never overlap each other or the screen edge.
float fitOffset(std::size_t n, float normal, float maxRowWidth) {
    if (n <= 1) return normal;
    const float fit = (maxRowWidth - CardRenderer::kWidth) / static_cast<float>(n - 1);
    return fit < normal ? fit : normal;
}

constexpr float kSingleRowMax = 1000.0f;   // one player hand, or the dealer
constexpr float kSplitRowMax = 540.0f;     // each split hand gets half the table minus margins

std::string outcomeText(const BlackjackTable::HandResult& r) {
    const std::string chips = (r.net > 0 ? "+" : "") + std::to_string(r.net);
    switch (r.outcome) {
        case Outcome::Blackjack:  return "BLACKJACK  " + chips;
        case Outcome::Win:        return "WIN  " + chips;
        case Outcome::DealerBust: return "WIN  " + chips + "  (dealer bust)";
        case Outcome::Push:       return "PUSH  0";
        case Outcome::Lose:       return "LOSE  " + chips;
        case Outcome::Bust:       return "BUST  " + chips;
    }
    return "";
}

Color outcomeColor(Outcome o) {
    switch (o) {
        case Outcome::Blackjack:  return kBlackjack;
        case Outcome::Win:
        case Outcome::DealerBust: return kWin;
        case Outcome::Push:       return kPush;
        case Outcome::Lose:
        case Outcome::Bust:       return kLose;
    }
    return kPush;
}

std::string signedChips(int net) {
    if (net > 0) return "+" + std::to_string(net);
    return std::to_string(net);
}
}  // namespace

bool TableView::holeDrawnFaceUp() const { return holeFaceUp_; }
bool TableView::holeGuardTriggered() const { return holeGuard_; }

void TableView::draw(const BlackjackTable& t, const ViewExtras& x) {
    holeFaceUp_ = false;
    holeGuard_ = false;
    drawFelt();
    drawCenterMessage(t);
    drawDealer(t);
    drawPlayer(t);
    // Control bar background (buttons are drawn on top by GuiGame).
    DrawRectangle(0, static_cast<int>(kControlBarY), kWidth, kHeight - static_cast<int>(kControlBarY),
                  Color{0, 0, 0, 110});
    DrawLine(0, static_cast<int>(kControlBarY), kWidth, static_cast<int>(kControlBarY), kFaintGold);
    drawHud(t, x);
    if (t.state() == State::GameOver) drawGameOver(t);
    drawToast(x);
}

void TableView::drawFelt() const {
    DrawRectangleGradientV(0, 0, kWidth, kHeight, kFeltTop, kFeltBottom);
    // Soft spotlight in the middle of the table and the curved table edge.
    DrawCircleGradient(kWidth / 2, 330, 560.0f, Color{60, 160, 95, 70}, Color{0, 0, 0, 0});
    DrawRing(Vector2{kWidth / 2.0f, -560.0f}, 1095.0f, 1101.0f, 0.0f, 360.0f, 180, kFaintGold);
    centeredText("BLACKJACK PAYS 3 TO 2", kWidth / 2.0f, 264, 30, kFaintGold);
    centeredText("Dealer must stand on all 17s  -  Insurance not offered", kWidth / 2.0f, 300, 18, kFaintGold);
}

void TableView::drawHud(const BlackjackTable& t, const ViewExtras& x) const {
    DrawRectangle(0, 0, kWidth, 44, kPanel);
    DrawText("BANKROLL", 20, 13, 18, kFaintGold);
    DrawText(std::to_string(t.bankroll()).c_str(), 122, 9, 26, RAYWHITE);
    DrawText("BET", 260, 13, 18, kFaintGold);
    DrawText(std::to_string(t.currentBet()).c_str(), 302, 9, 26, RAYWHITE);
    DrawText("SHOE", 420, 13, 18, kFaintGold);
    const std::string shoe = std::to_string(t.cardsInShoe()) + " cards";
    DrawText(shoe.c_str(), 474, 9, 26, RAYWHITE);

    std::string right = "F12: screenshot";
    if (x.autoplay) {
        right = "AUTOPLAY  round " + std::to_string(x.autoplayRound) + " / " + std::to_string(x.autoplayTotal);
    }
    const int w = MeasureText(right.c_str(), 20);
    DrawText(right.c_str(), kWidth - w - 20, 12, 20, x.autoplay ? kGold : Color{200, 220, 205, 200});
}

void TableView::drawDealer(const BlackjackTable& t) {
    const Hand& h = t.dealer().hand();
    centeredText("DEALER", kWidth / 2.0f, 48, 20, kFaintGold);
    if (h.empty()) return;

    // Hole card rule, enforced HERE in drawing: the second card is drawn face up only
    // if the model says it has been revealed AND the round is past the player's turn.
    const bool playerPhase = t.state() == State::Betting || t.state() == State::PlayerTurn;
    const bool modelRevealed = t.holeCardRevealed();
    if (modelRevealed && playerPhase) holeGuard_ = true;   // model bug: refuse to show it
    const bool showHole = modelRevealed && !playerPhase;

    const float offset = fitOffset(h.size(), kCardOffset, kSingleRowMax - 240.0f);   // room for the pill
    const float w = rowWidth(h.size(), offset);
    const float x0 = kWidth / 2.0f - w / 2.0f;
    for (std::size_t i = 0; i < h.size(); ++i) {
        const Vector2 p{x0 + static_cast<float>(i) * offset, kDealerY};
        if (i == 1 && !showHole) {
            cards_.drawFaceDown(p);
        } else {
            cards_.drawFaceUp(h.card(i), p);
            if (i == 1) holeFaceUp_ = true;
        }
    }

    // While hidden only the model's up-card text ("showing 10") is shown, never the total.
    const std::string label = showHole ? handLabel(h) : t.dealer().upCardText();
    const Color bg = showHole && h.isBust() ? kLose
                   : (showHole && h.isBlackjack() ? kBlackjack : Color{0, 0, 0, 150});
    const float pw = pillWidth(label, 22);
    pill(label, kWidth / 2.0f + w / 2.0f + kPillGap * 2 + pw / 2.0f, kDealerY + 50.0f, 22, bg, RAYWHITE);
}

void TableView::drawPlayer(const BlackjackTable& t) const {
    const Player& p = t.player();
    const State st = t.state();

    if (st == State::Betting) {
        // Pending bet shown as a chip on the betting circle.
        const Vector2 c{kWidth / 2.0f, kPlayerY + 80.0f};
        DrawCircleLinesV(c, 70, kFaintGold);
        DrawCircleLinesV(c, 72, kFaintGold);
        if (t.pendingBet() > 0) {
            DrawCircleV(Vector2{c.x + 3, c.y + 4}, 46, Color{0, 0, 0, 90});
            DrawCircleV(c, 46, Color{200, 40, 50, 255});
            DrawRing(c, 36, 44, 0, 360, 36, RAYWHITE);
            DrawCircleV(c, 34, Color{170, 30, 40, 255});
            centeredText(std::to_string(t.pendingBet()), c.x, c.y - 12, 26, RAYWHITE);
        } else {
            centeredText("BET", c.x, c.y - 11, 24, kFaintGold);
        }
        return;
    }
    if (st == State::GameOver) return;

    const std::size_t n = p.handCount();
    for (std::size_t hi = 0; hi < n; ++hi) {
        const Hand& h = p.hand(hi);
        // Split hands each own one half of the table; the fan shrinks to stay inside it.
        const float cx = n > 1 ? (hi == 0 ? kWidth * 0.25f : kWidth * 0.75f) : kWidth / 2.0f;
        const float offset = n > 1 ? fitOffset(h.size(), kSplitCardOffset, kSplitRowMax)
                                   : fitOffset(h.size(), kCardOffset, kSingleRowMax);
        const float w = rowWidth(h.size(), offset);
        const float x0 = cx - w / 2.0f;

        const bool active = st == State::PlayerTurn && n > 1 && t.activeHand() == hi;
        if (active) {
            const Rectangle glow{x0 - 16, kPlayerY - 16, w + 32, CardRenderer::kHeight + 32};
            DrawRectangleRounded(glow, 0.12f, 8, Color{255, 230, 120, 40});
            DrawRectangleRoundedLines(glow, 0.12f, 8, kGold);
        }
        for (std::size_t i = 0; i < h.size(); ++i) {
            cards_.drawFaceUp(h.card(i), Vector2{x0 + static_cast<float>(i) * offset, kPlayerY});
        }

        // Total + bet under the hand, laid out from their MEASURED widths so they can
        // never overlap (e.g. "BUST 26" next to "bet 1000 (x2)").
        const Color bg = h.isBust() ? kLose : (h.isBlackjack() ? kBlackjack : Color{0, 0, 0, 150});
        const std::string total = handLabel(h);
        std::string bet = "bet " + std::to_string(h.bet());
        if (h.isDoubled()) bet += " (x2)";
        const float tw = pillWidth(total, 22), bw = pillWidth(bet, 20);
        const float left = cx - (tw + kPillGap + bw) / 2.0f;
        const float pillY = kPlayerY + CardRenderer::kHeight + 14.0f;
        pill(total, left + tw / 2.0f, pillY, 22, bg, RAYWHITE);
        pill(bet, left + tw + kPillGap + bw / 2.0f, pillY + 1.0f, 20, Color{0, 0, 0, 110}, kGold);
        if (n > 1 && st != State::RoundOver) {
            centeredText("HAND " + std::to_string(hi + 1), cx, kPlayerY - 42, 20,
                         active ? kGold : kFaintGold);
        }

        // Result banner per hand.
        if (st == State::RoundOver && hi < t.results().size()) {
            const auto& r = t.results()[hi];
            pill(outcomeText(r), cx, kPlayerY - 46.0f, 26,
                 outcomeColor(r.outcome), RAYWHITE);
        }
    }
    if (n == 1 && st != State::RoundOver) centeredText("YOU", kWidth / 2.0f, kPlayerY - 26, 20,
                             kFaintGold);
}

void TableView::drawCenterMessage(const BlackjackTable& t) const {
    std::string msg;
    Color c = RAYWHITE;
    switch (t.state()) {
        case State::Betting:
            msg = t.reshuffledThisRound() ? "Shoe reshuffled  -  place your bet"
                                          : "Place your bet (10 - " + std::to_string(t.maxBet()) + "), then Deal";
            if (t.reshuffledThisRound()) c = kGold;
            break;
        case State::PlayerTurn: msg = ""; break;
        case State::DealerTurn: msg = "Dealer's turn"; break;
        case State::RoundOver:
            msg = t.dealerHadBlackjack() ? "Dealer has Blackjack.  Round: " + signedChips(t.roundNet()) + " chips"
                                         : "Round: " + signedChips(t.roundNet()) + " chips";
            c = t.roundNet() > 0 ? Color{140, 255, 160, 255} : (t.roundNet() < 0 ? Color{255, 150, 150, 255} : RAYWHITE);
            break;
        case State::GameOver: break;
    }
    if (msg.empty()) return;
    const int size = 26;
    const int w = MeasureText(msg.c_str(), size);
    DrawRectangleRounded(Rectangle{kWidth / 2.0f - static_cast<float>(w) / 2 - 20, 216,
                                   static_cast<float>(w) + 40, 38}, 0.5f, 8, Color{0, 0, 0, 140});
    centeredText(msg, kWidth / 2.0f, 222, size, c);
}

void TableView::drawGameOver(const BlackjackTable& t) const {
    DrawRectangle(0, 0, kWidth, kHeight, Color{0, 0, 0, 170});
    const Rectangle box{kWidth / 2.0f - 300, 170, 600, 300};
    DrawRectangleRounded(box, 0.1f, 8, Color{15, 60, 35, 245});
    DrawRectangleRoundedLines(box, 0.1f, 8, kGold);
    centeredText("GAME OVER", kWidth / 2.0f, 200, 56, kGold);
    centeredText("You have " + std::to_string(t.bankroll()) + " chips left -", kWidth / 2.0f, 280, 24, RAYWHITE);
    centeredText("the minimum bet is 10.", kWidth / 2.0f, 310, 24, RAYWHITE);
}

void TableView::drawToast(const ViewExtras& x) const {
    if (x.toast.empty() || x.toastAlpha <= 0.0f) return;
    const unsigned char a = static_cast<unsigned char>(255.0f * (x.toastAlpha > 1.0f ? 1.0f : x.toastAlpha));
    const int w = MeasureText(x.toast.c_str(), 20);
    DrawRectangleRounded(Rectangle{kWidth / 2.0f - static_cast<float>(w) / 2 - 16, 572, static_cast<float>(w) + 32, 32},
                         0.5f, 8, Color{0, 0, 0, static_cast<unsigned char>(a * 0.7f)});
    DrawText(x.toast.c_str(), kWidth / 2 - w / 2, 578, 20, Color{255, 255, 255, a});
}
