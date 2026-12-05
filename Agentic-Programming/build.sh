#!/usr/bin/env bash
# Builds the console and GUI versions of Blackjack.
# Run from Git Bash or the MSYS2 UCRT64 shell:  bash build.sh
# Afterwards blackjack_gui.exe can be launched by double-clicking it,
# because the raylib/GLFW/runtime DLLs it needs are copied next to it.
set -e
cd "$(dirname "$0")"
export PATH=/c/msys64/ucrt64/bin:$PATH

CORE="src/Card.cpp src/Shoe.cpp src/Hand.cpp src/Participant.cpp src/Bettor.cpp \
src/Player.cpp src/Dealer.cpp src/Rules.cpp src/BlackjackTable.cpp"

echo "Building console version -> blackjack.exe"
g++ -std=c++17 -Wall -Wextra -o blackjack src/*.cpp \
  || echo "  (console build failed - is blackjack.exe still running? Close it and retry.)"

echo "Building GUI version -> blackjack_gui.exe"
g++ -std=c++17 -Wall -Wextra -Isrc -o blackjack_gui gui/*.cpp $CORE \
  -lraylib -lopengl32 -lgdi32 -lwinmm

echo "Copying required DLLs next to blackjack_gui.exe"
for dll in $(ldd blackjack_gui.exe | grep -i "/ucrt64/" | awk '{print $3}' | sort -u); do
  cp -u "$dll" .
  echo "  $(basename "$dll")"
done

echo "Done. Run ./blackjack_gui.exe (or double-click it in File Explorer)."
