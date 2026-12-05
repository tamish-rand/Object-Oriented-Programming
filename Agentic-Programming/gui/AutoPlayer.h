#ifndef BLACKJACK_GUI_AUTOPLAYER_H
#define BLACKJACK_GUI_AUTOPLAYER_H

#include <random>
#include <string>

#include "BlackjackTable.h"
#include "TableView.h"

// AutoPlayer: the --autoplay driver. Plays N rounds on a BlackjackTable with random
// LEGAL actions, probes random ILLEGAL actions (which the model must refuse), and
// checks the invariants every frame (312 cards, bankroll >= 0, hole card never
// revealed or drawn face up during Betting/PlayerTurn). It never decides legality
// itself: every "is this legal?" question goes to BlackjackTable's can...() queries.
// No window code; GuiGame calls tick() and checkInvariants() once per frame.
class AutoPlayer {
public:
    static constexpr float kDealerDelay = 0.10f;   // dealer step pace while autoplaying

    AutoPlayer(int rounds, unsigned seed);

    // Performs at most one action on the table (paced internally). The dealer's
    // steps are NOT done here; GuiGame paces them like in normal play.
    void tick(BlackjackTable& table, float dt);

    // Call after the frame is drawn so the view's hole-card record is current.
    void checkInvariants(const BlackjackTable& table, const TableView& view);

    bool finished() const;     // N rounds completed
    bool failed() const;
    int roundsDone() const;
    int totalRounds() const;

    // Final line for stdout and the process exit code (0 pass/stopped, 1 fail).
    std::string report(const BlackjackTable& table) const;
    int exitCode() const;

private:
    struct Attempt { bool legal; bool accepted; };
    static bool legalNow(const BlackjackTable& t, int action);
    static Attempt attempt(BlackjackTable& t, int action);
    void fail(const std::string& message);

    int rounds_;
    std::mt19937 rng_;
    float timer_ = 0.0f;
    int roundsDone_ = 0;
    long long framesChecked_ = 0;
    int illegalProbes_ = 0;
    bool failed_ = false;
    std::string failure_;
};

#endif
