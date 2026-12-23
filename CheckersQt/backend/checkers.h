#pragma once
#include <array>
#include <string>
#include <vector>

struct Move {
    int from, to, captured;
};

// Taqhtaki vichaky, herty, jamanaky ev qayleri patmutyuny.
struct Game {
    std::array<char, 64> board{};
    char turn = 'r';
    char winner = '.';
    std::string reason = "-";
    int forced = -1;
    long long deadline = 0;
    std::vector<Move> history;
};

constexpr long long TurnSeconds = 60;
Game newGame(long long now);
Game challengeGame();
std::string squareName(int square);
int readSquare(const std::string& text);
std::vector<Move> legalMoves(const Game& game);
bool play(Game& game, int from, int to, long long now);
bool expire(Game& game, long long now);
bool botTurn(Game& game, long long now);
