#ifndef BLACKJACK_GUI_TABLEVIEW_H
#define BLACKJACK_GUI_TABLEVIEW_H

#include <string>

#include "raylib.h"

#include "BlackjackTable.h"
#include "CardRenderer.h"

// Extra, non-game information the window loop wants shown (never game state).
struct ViewExtras {
    bool autoplay = false;
    int autoplayRound = 0;
    int autoplayTotal = 0;
    std::string toast;        // short notice, e.g. "Screenshot saved"
    float toastAlpha = 0.0f;  // 0..1
};

// TableView: draws the whole table from BlackjackTable's READ-ONLY state
// (it only receives a const reference, so it cannot change the game).
// Felt, dealer and player hands with totals, bets, bankroll, shoe count,
// messages, result banners and the game-over overlay. Buttons are drawn by
// their owner (GuiGame).
class TableView {
public:
    static constexpr int kWidth = 1280;
    static constexpr int kHeight = 720;
    static constexpr float kControlBarY = 612.0f;

    void draw(const BlackjackTable& table, const ViewExtras& extras);

    // What happened while drawing the last frame (checked by --autoplay).
    bool holeDrawnFaceUp() const;       // the dealer's hole card was drawn face up
    bool holeGuardTriggered() const;    // model said "revealed" in a state where that is illegal

private:
    void drawFelt() const;
    void drawHud(const BlackjackTable& t, const ViewExtras& x) const;
    void drawDealer(const BlackjackTable& t);
    void drawPlayer(const BlackjackTable& t) const;
    void drawCenterMessage(const BlackjackTable& t) const;
    void drawGameOver(const BlackjackTable& t) const;
    void drawToast(const ViewExtras& x) const;

    CardRenderer cards_;
    bool holeFaceUp_ = false;
    bool holeGuard_ = false;
};

#endif
