#include "save.h"
#include <cstdlib>
#include <iostream>

static void check(bool yes, const char* what) {
    if (!yes) { std::cerr << "FAIL: " << what << '\n'; std::exit(1); }
}

// Stugum enq kanonnery aranc Qt patuhan bacelu.
int main() {
    const int a1 = readSquare("a1"), b2 = readSquare("b2"), c3 = readSquare("c3");
    const int e5 = readSquare("e5"), g7 = readSquare("g7");
    Game game = newGame(100);
    check(game.deadline == 160 && legalMoves(game).size() == 7, "initial board and deadline");
    check(play(game, c3, readSquare("d4"), 115), "opening move");
    check(game.turn == 'w' && game.deadline == 175, "new turn restarts deadline");

    game = challengeGame();
    game.deadline = 170;
    check(!play(game, a1, b2, 130), "reject a quiet move when a capture exists");
    check(play(game, c3, e5, 140) && game.forced == e5 &&
          game.turn == 'r' && game.deadline == 170, "multi-jump does not reset timer");

    Profile before;
    before.name = "Rubina";
    before.guest = "Friend";
    before.redWins = 2;
    before.match = game;
    const std::filesystem::path testFile = "checkers-test-save.txt";
    check(saveProfile(testFile, before), "serialize");
    Profile restored;
    check(loadProfile(testFile, restored) && restored.name == "Rubina" &&
          restored.redWins == 2 && restored.match && restored.match->forced == e5, "deserialize");
    check(legalMoves(*restored.match).size() == 1 &&
          play(*restored.match, e5, g7, 145), "resume the same piece");
    check(restored.match->turn == 'w' && restored.match->deadline == 205, "clock after chain");
    check(expire(*restored.match, 205) && restored.match->winner == 'r' &&
          !expire(*restored.match, 206), "timeout can be processed once");
    std::filesystem::remove(testFile);

    game = challengeGame();
    check(play(game, c3, e5, 0) && play(game, e5, g7, 0), "challenge double capture");
    check(botTurn(game, 0) && game.history.back().from == readSquare("c7") &&
          game.history.back().to == readSquare("b6"), "real bot response");
    check(play(game, readSquare("a5"), readSquare("c7"), 0) && game.winner == 'r',
          "player can win the candy challenge after bot response");

    game = Game{};
    game.board.fill('.');
    game.board[readSquare("b6")] = 'r';
    game.board[readSquare("c7")] = 'w';
    game.board[readSquare("e7")] = 'w';
    check(play(game, readSquare("b6"), readSquare("d8"), 0) &&
          game.board[readSquare("d8")] == 'R' && game.turn == 'w' && game.forced == -1,
          "crowning ends the turn");
    game = Game{};
    game.board.fill('.');
    game.board[readSquare("e5")] = 'r';
    game.board[readSquare("d4")] = 'w';
    game.board[a1] = 'r';
    check(!play(game, a1, b2, 0), "backward capture is compulsory");
    check(play(game, readSquare("e5"), c3, 0) && game.board[readSquare("d4")] == '.',
          "a regular piece can capture backward");

    game = Game{};
    game.board.fill('.');
    game.board[readSquare("e5")] = 'r';
    game.board[readSquare("g7")] = 'w';
    check(!play(game, readSquare("e5"), readSquare("d4"), 0), "ordinary backward move not allowed");

    game = Game{};
    game.board.fill('.');
    game.board[a1] = 'R';
    game.board[readSquare("h6")] = 'w';
    check(play(game, a1, readSquare("h8"), 0), "king crosses a clear diagonal");

    game = Game{};
    game.board.fill('.');
    game.board[a1] = 'R';
    game.board[readSquare("b2")] = 'r';
    game.board[readSquare("d4")] = 'w';
    check(!play(game, a1, e5, 0), "king may never cross a friendly piece");

    game = Game{};
    game.board.fill('.');
    game.board[a1] = 'R';
    game.board[readSquare("d4")] = 'w';
    game.board[readSquare("f6")] = 'w';
    check(!play(game, a1, g7, 0), "king cannot jump two opponents in one move");
    check(play(game, a1, e5, 0) && game.forced == e5 && game.turn == 'r',
          "long capture keeps the same piece when a second jump is available");
    check(legalMoves(game).size() == 2 && play(game, e5, readSquare("h8"), 0) &&
          game.winner == 'r', "king can choose an empty landing farther beyond the opponent");

    std::cout << "All checkers core tests passed.\n";
}
