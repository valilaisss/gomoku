# Собираем и запускаем игру
set -e
cd "$(dirname "$0")"
c++ -std=c++17 -Wall -Wextra -Wpedantic main.cpp console.cpp game.cpp storage.cpp files.cpp -o gomoku
exec ./gomoku
