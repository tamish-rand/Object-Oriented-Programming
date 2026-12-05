#!/usr/bin/env bash
# Black-box scripted runs of blackjack.exe (Tester agent).
# Usage (Git Bash, from Agentic-Programming/):  bash tests/blackbox.sh   [BLACKJACK_EXE=path to use another build]
# Every run is wrapped in `timeout 10`; exit code 124 = hang, >=128 or non-zero = crash.
# Each case prints: [PASS|FAIL] <id> <description> (exit=<code>) and, on failure, why.

cd "$(dirname "$0")/.." || exit 1
EXE="${BLACKJACK_EXE:-./blackjack.exe}"   # override, e.g. BLACKJACK_EXE=tests/blackjack_console.exe
OUTDIR=tests/blackbox_out
mkdir -p "$OUTDIR"
pass=0; fail=0

# run_case ID "description" seed "printf-input" "must-match regex;..." "must-not-match regex;..." [min count of re-asks pattern]
run_case() {
    local id="$1" desc="$2" seed="$3" input="$4" musts="$5" nots="$6"
    local out="$OUTDIR/$id.txt"
    printf -- "$input" | timeout 10 "$EXE" $seed > "$out" 2>&1
    local code=$?
    local why=""
    [ $code -eq 124 ] && why="HANG (timeout)"
    [ -z "$why" ] && [ $code -ne 0 ] && why="non-zero exit $code"
    [ -z "$why" ] && ! grep -q "Final bankroll" "$out" && why="no 'Final bankroll' line (did not exit cleanly)"
    local IFS=';'
    for p in $musts; do [ -z "$why" ] && [ -n "$p" ] && ! grep -Eq -- "$p" "$out" && why="missing /$p/"; done
    for p in $nots;  do [ -z "$why" ] && [ -n "$p" ] && grep -Eq -- "$p" "$out" && why="unexpected /$p/"; done
    if [ -z "$why" ]; then pass=$((pass+1)); echo "[PASS] $id $desc (exit=$code)";
    else fail=$((fail+1)); echo "[FAIL] $id $desc (exit=$code): $why"; fi
}

Q="Place your bet \\(10-500\\)"
run_case B01 "Letters for bet re-asks"            1 'abc\n100\nS\nQ\n'   "'abc' is not a valid whole number;Bankroll: 1100" ""
run_case B02 "Empty line for bet re-asks"         1 '\n100\nS\nQ\n'      "Please enter a bet amount;Bankroll: 1100" ""
run_case B03 "Negative bet re-asks"               1 '-50\n100\nS\nQ\n'   "'-50' is not a valid whole number;Bankroll: 1100" ""
run_case B04 "Bet 0 re-asks"                      1 '0\n100\nS\nQ\n'     "Bet must be between 10 and 500;Bankroll: 1100" ""
run_case B05 "Bet 9 re-asks"                      1 '9\n100\nS\nQ\n'     "Bet must be between 10 and 500;Bankroll: 1100" ""
run_case B06 "Bet 501 re-asks"                    1 '501\n100\nS\nQ\n'   "Bet must be between 10 and 500;Bankroll: 1100" ""
run_case B07 "Huge number 99999999999999999999"   1 '99999999999999999999\n100\nS\nQ\n' "Bet must be between 10 and 500;Bankroll: 1100" ""
run_case B08 "Trailing junk 100abc / '100 50' / 1.5" 1 '100abc\n100 50\n1.5\n100\nS\nQ\n' "'100abc' is not a valid;'100 50' is not a valid;'1.5' is not a valid;Bankroll: 1100" ""
run_case B09 "Boundary bets 10 and 500 accepted"  1 '10\nS\nY\n500\nS\nQ\n' "bet 10;bet 500" "Bet must be"
run_case B10 "Bet more than bankroll (10 left) re-asks" 2 '500\nS\nY\n490\nH\nH\nH\nH\nY\n11\n10\nH\nH\nH\nH\nH\n' "Place your bet \\(10-10\\);Bet must be between 10 and 10" ""
run_case B11 "P without a pair rejected"          1 '100\nP\nS\nQ\n'     "can't split;Bankroll: 1100" "Split into"
run_case B12 "D after hit rejected"               7 '100\nH\nD\nS\nQ\n'  "can't double down" "Doubled down"
run_case B13 "Lowercase actions h / s / y / q"    7 '100\nh\ns\ny\n10\ns\nq\n' "\\[8D\\] \\[6H\\] \\[2S\\]" "not a valid move"
run_case B14 "Multi-letter action 'hit' rejected" 1 '100\nhit\nS\nQ\n'   "Please enter one letter;Bankroll: 1100" ""
run_case B15 "Invalid letter action 'x' rejected" 1 '100\nx\nS\nQ\n'     "'x' is not a valid move;Bankroll: 1100" ""
run_case B16 "EOF at bet prompt"                  1 ''                   "Input ended;Final bankroll: 1000" "Dealer :"
run_case B17 "EOF after only junk bets"           1 'abc\n\n-1\n'        "Input ended;Final bankroll: 1000" ""
run_case B18 "EOF at action prompt stands + settles" 7 '100\n'           "End of input - standing;Dealer reveals;Results:" ""
run_case B19 "EOF at play-again prompt quits"     1 '100\nS\n'           "Play another round;Final bankroll: 1100" ""
run_case B20 "Bad play-again answers re-ask"      1 '100\nS\nmaybe\nyes\n\nQ\n' "Please enter Y to play again or Q to quit;Final bankroll: 1100" ""
run_case B21 "CRLF line endings accepted"         1 '100\r\nS\r\nQ\r\n'  "Bankroll: 1100;Final bankroll: 1100" "not a valid"
run_case B22 "Whitespace around bet accepted"     1 '   100   \nS\nQ\n'  "Bankroll: 1100" "not a valid"
run_case B23 "Invalid seed argument ignored"      abc '100\nQ\n'         "Ignoring invalid seed" ""
run_case B24 "Dealer peek blackjack ends round"   2 '100\nQ\n'           "Dealer has BLACKJACK;Dealer wins \\(-100 chips\\)" "Your move"
run_case B25 "Hole card shown as [?] before player acts" 1 '100\nS\nQ\n' "Dealer : \\[4H\\] \\[\\?\\]" ""
# Iteration 2 (leading zeros accepted, silent peek)
run_case B31 "Leading zeros: 0000000050 accepted as 50" 1 '0000000050\nS\nQ\n' "bet 50;Bankroll: 1050" "Bet must be;not a valid"
run_case B32 "Leading zeros: 000 rejected as 0 (range)" 1 '000\n100\nS\nQ\n' "Bet must be between 10 and 500;Bankroll: 1100" ""
run_case B33 "1+20 zeros rejected; 32-digit zero-padded 50 accepted" 1 '100000000000000000000\n00000000000000000000000000000050\nS\nQ\n' "Bet must be between 10 and 500;bet 50;Bankroll: 1050" ""
run_case B34 "Silent peek: dealer A-up without BJ, no peek message" 6 '100\nS\nQ\n' "Dealer : \[AC\] \[\?\];Your move" "no blackjack;checks the hole"
run_case B35 "Silent peek: dealer K-up without BJ, no peek message" 10 '100\nS\nQ\n' "Dealer : \[KS\] \[\?\];Your move" "no blackjack;checks the hole"
run_case B36 "Single doubled hand shows (doubled)" 7 '100\nD\nQ\n' "bet 200 \(doubled\)" ""

# B26: long random garbage (binary) on stdin
head -c 300000 /dev/urandom > "$OUTDIR/garbage.bin"
timeout 10 "$EXE" 3 < "$OUTDIR/garbage.bin" > "$OUTDIR/B26.txt" 2>&1; code=$?
if [ $code -eq 0 ] && grep -q "Final bankroll" "$OUTDIR/B26.txt"; then pass=$((pass+1)); echo "[PASS] B26 300 KB random binary garbage (exit=$code)"; else fail=$((fail+1)); echo "[FAIL] B26 300 KB random binary garbage (exit=$code)"; fi

# B27: long printable garbage lines incl. digits, signs, letters
tr -dc 'A-Za-z0-9 +\-.\n' < /dev/urandom | head -c 300000 > "$OUTDIR/garbage.txt"
timeout 10 "$EXE" 4 < "$OUTDIR/garbage.txt" > "$OUTDIR/B27.txt" 2>&1; code=$?
if [ $code -eq 0 ] && grep -q "Final bankroll" "$OUTDIR/B27.txt"; then pass=$((pass+1)); echo "[PASS] B27 300 KB printable garbage (exit=$code)"; else fail=$((fail+1)); echo "[FAIL] B27 300 KB printable garbage (exit=$code)"; fi

# B28: one 1 MB line with no newline
head -c 1000000 /dev/zero | tr '\0' '7' > "$OUTDIR/longline.txt"
timeout 10 "$EXE" 5 < "$OUTDIR/longline.txt" > "$OUTDIR/B28.txt" 2>&1; code=$?
if [ $code -eq 0 ] && grep -q "Bet must be between" "$OUTDIR/B28.txt" && grep -q "Final bankroll" "$OUTDIR/B28.txt"; then pass=$((pass+1)); echo "[PASS] B28 single 1,000,000-digit line, no newline (exit=$code)"; else fail=$((fail+1)); echo "[FAIL] B28 single 1,000,000-digit line (exit=$code)"; fi

# B29: long session, 3000 rounds of minimum bet + stand
{ for i in $(seq 1 3000); do printf '10\nS\nY\n'; done; printf 'Q\n'; } > "$OUTDIR/long_session.txt"
timeout 10 "$EXE" 6 < "$OUTDIR/long_session.txt" > "$OUTDIR/B29.txt" 2>&1; code=$?
rounds=$(grep -c "Place your bet" "$OUTDIR/B29.txt"); resh=$(grep -c "reshuffling" "$OUTDIR/B29.txt")
neg=$(grep -Ec "Bankroll: -" "$OUTDIR/B29.txt")
if [ $code -eq 0 ] && grep -q "Final bankroll" "$OUTDIR/B29.txt" && [ "$resh" -gt 0 ] && [ "$neg" -eq 0 ]; then pass=$((pass+1)); echo "[PASS] B29 long session: $rounds bet prompts, $resh reshuffles, no negative bankroll (exit=$code)"; else fail=$((fail+1)); echo "[FAIL] B29 long session: rounds=$rounds reshuffles=$resh neg=$neg (exit=$code)"; fi

# B30: long session with random actions (H/S/D/P, mixed case, junk) and max bets until broke or EOF
{ acts=(H S D P h s d p x); for r in $(seq 1 1500); do echo $((10 + RANDOM % 51)); for k in 1 2 3 4 5 6; do echo ${acts[$((RANDOM % 9))]}; done; for k in 1 2 3 4 5 6; do echo S; done; echo Y; done; echo Q; } > "$OUTDIR/random_session.txt"
timeout 10 "$EXE" 8 < "$OUTDIR/random_session.txt" > "$OUTDIR/B30.txt" 2>&1; code=$?
neg=$(grep -Ec "Bankroll: -" "$OUTDIR/B30.txt")
if [ $code -eq 0 ] && grep -q "Final bankroll" "$OUTDIR/B30.txt" && [ "$neg" -eq 0 ]; then pass=$((pass+1)); echo "[PASS] B30 random-action session ($(grep -c 'Results:' "$OUTDIR/B30.txt") rounds, $(grep -c 'Split into' "$OUTDIR/B30.txt") splits, $(grep -c 'Doubled down' "$OUTDIR/B30.txt") doubles) (exit=$code)"; else fail=$((fail+1)); echo "[FAIL] B30 random-action session (exit=$code, neg=$neg)"; fi

echo
echo "BLACKBOX SUMMARY: $pass passed, $fail failed, $((pass+fail)) total"
