#include "save.h"
#include <fstream>
#include <iomanip>

bool validName(const std::string& text) {
    if (text.size() > 64) return false;
    for (unsigned char c : text) if (c < 32 || c == 127) return false;
    return true;
}

// Xaxi vichaky grum enq parz tekstov, vor heto kardank.
static void writeGame(std::ostream& out, const std::optional<Game>& value) {
    if (!value) { out << "0\n"; return; }
    const Game& game = *value;
    out << "1 " << game.turn << ' ' << game.winner << ' ' << game.reason << ' '
        << game.forced << ' ' << game.deadline << '\n';
    for (char piece : game.board) out << piece;
    out << '\n' << game.history.size() << '\n';
    for (const Move& move : game.history)
        out << move.from << ' ' << move.to << ' ' << move.captured << '\n';
}

// Kardaluc stugum enq tvyalnery, vor sxal fayly chbacvi.
static bool readGame(std::istream& in, std::optional<Game>& value) {
    int exists;
    if (!(in >> exists) || (exists != 0 && exists != 1)) return false;
    if (!exists) { value.reset(); return true; }
    Game game;
    std::string board;
    int moveCount;

    // Nax kardum enq vichaky, heto arandzin stugum enq amen arjeqy.
    if (!(in >> game.turn >> game.winner >> game.reason >> game.forced >>
          game.deadline >> board >> moveCount)) return false;
    if (game.turn != 'r' && game.turn != 'w') return false;
    if (game.winner != '.' && game.winner != 'r' && game.winner != 'w') return false;
    if (game.reason != "-" && game.reason != "timeout" && game.reason != "no-moves") return false;
    if ((game.winner == '.') != (game.reason == "-")) return false;
    if (game.forced < -1 || game.forced > 63) return false;
    if (game.deadline < 0 || game.deadline > 10000000000LL) return false;
    if (board.size() != 64 || moveCount < 0 || moveCount > 120) return false;

    // Taqhtakum petq e linen miayn chanachvac qarer ev datark vandakner.
    int reds = 0, whites = 0;
    for (int i = 0; i < 64; ++i) {
        const char c = board[i];
        if (std::string(".rRwW").find(c) == std::string::npos ||
            (c != '.' && ((i / 8 + i % 8) % 2))) return false;
        if (c == 'r' || c == 'R') ++reds;
        if (c == 'w' || c == 'W') ++whites;
        game.board[i] = c;
    }
    if (reds > 12 || whites > 12) return false;
    for (int i = 0; i < moveCount; ++i) {
        Move move{};
        if (!(in >> move.from >> move.to >> move.captured) || move.from < 0 || move.from > 63 ||
            move.to < 0 || move.to > 63 || move.captured < -1 || move.captured > 63) return false;
        game.history.push_back(move);
    }
    if (game.winner == '.' && legalMoves(game).empty()) return false;
    if (game.forced >= 0 && (game.winner != '.' || game.history.empty() ||
        game.history.back().to != game.forced || game.history.back().captured < 0)) return false;
    value = game;
    return true;
}

bool loadProfile(const std::filesystem::path& file, Profile& profile) {
    std::error_code error;
    if (std::filesystem::file_size(file, error) > 20000 || error) return false;
    std::ifstream in(file, std::ios::binary);
    Profile next;
    std::string tag;
    int version;
    if (!(in >> tag >> version) || tag != "CPP_CHECKERS" || version != 1 ||
        !(in >> std::quoted(next.name) >> std::quoted(next.guest) >> next.redWins >> next.whiteWins) ||
        !validName(next.name) || !validName(next.guest) ||
        next.redWins < 0 || next.redWins > 1000000 || next.whiteWins < 0 || next.whiteWins > 1000000 ||
        !readGame(in, next.match) || !readGame(in, next.challenge)) return false;
    if ((next.match && ((next.match->winner == '.') != (next.match->deadline > 0))) ||
        (next.challenge && next.challenge->deadline != 0)) return false;
    in >> std::ws;
    if (!in.eof()) return false;
    profile = next;
    return true;
}

// Nax grum enq jamanakavor faylum, heto poxarinum hin fayly.
bool saveProfile(const std::filesystem::path& file, const Profile& profile) {
    std::filesystem::path temp = file;
    temp += ".tmp";
    std::ofstream out(temp, std::ios::binary);
    if (!out) return false;
    out << "CPP_CHECKERS 1\n" << std::quoted(profile.name) << '\n'
        << std::quoted(profile.guest) << '\n' << profile.redWins << ' ' << profile.whiteWins << '\n';
    writeGame(out, profile.match);
    writeGame(out, profile.challenge);
    out.close();
    if (!out) return false;
    std::error_code error;
    std::filesystem::rename(temp, file, error);
    if (!error) return true;
    std::error_code ignored;
    std::filesystem::remove(temp, ignored);
    return false;
}
