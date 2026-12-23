#include "checkers.h"

static char owner(char piece) {
    if (piece == 'r' || piece == 'R') return 'r';
    if (piece == 'w' || piece == 'W') return 'w';
    return '.';
}

static char opponent(char side) {
    return side == 'r' ? 'w' : 'r';
}

std::string squareName(int index) {
    if (index < 0 || index >= 64) return "-";
    return {char('a' + index % 8), char('1' + index / 8)};
}

int readSquare(const std::string& text) {
    if (text.size() != 2 || text[0] < 'a' || text[0] > 'h' ||
        text[1] < '1' || text[1] > '8') return -1;
    return (text[1] - '1') * 8 + (text[0] - 'a');
}

Game newGame(long long now) {
    Game game;
    game.board.fill('.');
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            if ((row + col) % 2 != 0) continue;
            if (row < 3) game.board[row * 8 + col] = 'r';
            if (row > 4) game.board[row * 8 + col] = 'w';
        }
    }
    game.deadline = now + TurnSeconds;
    return game;
}

Game challengeGame() {
    Game game;
    game.board.fill('.');
    // Martahraveri hamar sksum enq mi qani nakhapes yntrac qarov.
    for (const char* square : {"a1", "c3", "a5"}) {
        const int index = readSquare(square);
        if (index >= 0) game.board[index] = 'r';
    }
    for (const char* square : {"d4", "f6", "c7"}) {
        const int index = readSquare(square);
        if (index >= 0) game.board[index] = 'w';
    }
    return game;
}

static bool inside(int row, int col) {
    return row >= 0 && row < 8 && col >= 0 && col < 8;
}

// Sovorakan qary miayn araj e qaylum, bayc karogh e het vercnel.
static void addManMove(const Game& game, int from, int rowStep, int colStep,
                       bool capture, std::vector<Move>& moves) {
    const int row = from / 8;
    const int col = from % 8;
    const int distance = capture ? 2 : 1;
    const int nextRow = row + rowStep * distance;
    const int nextCol = col + colStep * distance;
    if (!inside(nextRow, nextCol)) return;

    const int to = nextRow * 8 + nextCol;
    if (game.board[to] != '.') return;

    int captured = -1;
    if (capture) {
        captured = (row + rowStep) * 8 + (col + colStep);
        if (owner(game.board[captured]) != opponent(game.turn)) return;
    }
    moves.push_back({from, to, captured});
}

// Damkan nayum e mi ankyunagcov, minchev vor mi ban pakum e chanaparhy.
static void addKingMoves(const Game& game, int from, int rowStep, int colStep,
                         bool capture, std::vector<Move>& moves) {
    int row = from / 8 + rowStep;
    int col = from % 8 + colStep;
    int captured = -1;

    while (inside(row, col)) {
        const int to = row * 8 + col;
        const char piece = game.board[to];

        if (piece == '.') {
            if (!capture || captured != -1) moves.push_back({from, to, captured});
        } else {
            // Mi trichqov karogh enq vercnel miayn mek hakarakordi qar.
            if (!capture || captured != -1 || owner(piece) != opponent(game.turn)) break;
            captured = to;
        }

        row += rowStep;
        col += colStep;
    }
}

static void movesFor(const Game& game, int from, bool capture, std::vector<Move>& moves) {
    const char piece = game.board[from];
    if (owner(piece) != game.turn) return;

    const bool king = piece == 'R' || piece == 'W';
    const int forward = game.turn == 'r' ? 1 : -1;
    for (int rowStep : {-1, 1}) {
        if (!king && !capture && rowStep != forward) continue;
        for (int colStep : {-1, 1}) {
            if (king) addKingMoves(game, from, rowStep, colStep, capture, moves);
            else addManMove(game, from, rowStep, colStep, capture, moves);
        }
    }
}

// Skzbum pntrel vercnelu qaylery. Ete kan, sovorakan qayl chenq tuyl talis.
std::vector<Move> legalMoves(const Game& game) {
    std::vector<Move> moves;
    if (game.winner != '.') return moves;
    if (game.forced != -1) {
        movesFor(game, game.forced, true, moves);
        return moves;
    }
    for (int i = 0; i < 64; ++i) movesFor(game, i, true, moves);
    if (!moves.empty()) return moves;
    for (int i = 0; i < 64; ++i) movesFor(game, i, false, moves);
    return moves;
}

// Zhamanaky stugum enq pahvac verjnazhamketov, vor pakelu depqum el hashvi.
bool expire(Game& game, long long now) {
    if (game.winner != '.' || game.deadline == 0 || now < game.deadline) return false;
    game.winner = opponent(game.turn);
    game.reason = "timeout";
    game.forced = -1;
    game.deadline = 0;
    return true;
}

// Miayn orinakan qayln e poxum taqhtaky.
bool play(Game& game, int from, int to, long long now) {
    for (const Move& move : legalMoves(game)) {
        if (move.from != from || move.to != to) continue;
        char piece = game.board[from];
        game.board[from] = '.';
        if (move.captured >= 0) game.board[move.captured] = '.';
        const int lastRow = to / 8;
        const bool crown = (piece == 'r' && lastRow == 7) ||
                           (piece == 'w' && lastRow == 0);
        if (crown) piece = game.turn == 'r' ? 'R' : 'W';
        game.board[to] = piece;
        game.history.push_back(move);
        if (game.history.size() > 120) game.history.erase(game.history.begin());
        game.forced = -1;
        // Ete nuyn qarov nor vercnelu qayl ka, herty nuynn e mnum.
        if (move.captured >= 0 && !crown) {
            game.forced = to;
            if (!legalMoves(game).empty()) return true;
            game.forced = -1;
        }
        const char previousPlayer = game.turn;
        game.turn = opponent(game.turn);
        if (legalMoves(game).empty()) {
            game.winner = previousPlayer;
            game.reason = "no-moves";
            game.deadline = 0;
        } else if (game.deadline > 0) {
            game.deadline = now + TurnSeconds;
        }
        return true;
    }
    return false;
}

// Boty vercnum e cucaki arajin orinakan qayly.
bool botTurn(Game& game, long long now) {
    if (game.turn != 'w' || game.winner != '.') return false;
    do {
        const auto moves = legalMoves(game);
        if (moves.empty()) return false;
        const Move firstMove = moves.front();
        if (!play(game, firstMove.from, firstMove.to, now)) return false;
    } while (game.forced >= 0);
    return true;
}
