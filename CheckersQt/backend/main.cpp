#include "save.h"
#include <chrono>
#include <fstream>
#include <iostream>

static const std::filesystem::path saveFile = "checkers-save.txt";

static int fail(const std::string& message) {
    std::cerr << message << '\n';
    return 1;
}

static long long timeNow() {
    using namespace std::chrono;
    return duration_cast<seconds>(system_clock::now().time_since_epoch()).count();
}

static void award(Profile& profile, char winner) {
    int& wins = winner == 'r' ? profile.redWins : profile.whiteWins;
    if (wins < 1000000) ++wins;
}

// Vichaky tpum enq toxerov, vor Qt-n kardal karoxana.
static void printState(const Profile& p, const std::optional<Game>& game) {
    std::cout << "NAME " << p.name << "\nGUEST " << p.guest << "\nSCORE "
              << p.redWins << ' ' << p.whiteWins << "\nSAVED " << bool(p.match)
              << "\nACTIVE " << (p.match && p.match->winner == '.') << '\n';
    if (!game) return;
    std::cout << "BOARD ";
    for (char c : game->board) std::cout << c;
    std::cout << "\nTURN " << game->turn << "\nWINNER " << game->winner
              << "\nREASON " << game->reason << "\nDEADLINE " << game->deadline
              << "\nFORCED " << squareName(game->forced) << '\n';
    for (const auto& m : legalMoves(*game))
        std::cout << "MOVE " << squareName(m.from) << ' ' << squareName(m.to) << ' '
                  << squareName(m.captured) << '\n';
    for (const auto& m : game->history)
        std::cout << "HISTORY " << squareName(m.from) << ' ' << squareName(m.to) << ' '
                  << squareName(m.captured) << '\n';
}

static bool importProfile(Profile& profile) {
    const std::filesystem::path incoming = "checkers-import.tmp";
    std::string data;
    for (char c; data.size() <= 20000 && std::cin.get(c);) data += c;
    if (data.size() > 20000) return false;
    std::ofstream out(incoming, std::ios::binary);
    if (!out) return false;
    out.write(data.data(), static_cast<std::streamsize>(data.size()));
    out.close();
    const bool ok = out && loadProfile(incoming, profile);
    std::error_code ignored;
    std::filesystem::remove(incoming, ignored);
    return ok;
}

int main(int argc, char* argv[]) {
    const std::string command = argc > 1 ? argv[1] : "help";
    if (command == "help") {
        std::cout << "checkers_backend name | new | state [bot] | move match|bot FROM TO\n"
                     "checkers_backend bot-new | bot-full | bot-step | export | import\n"
                     "name/new read a single name line from stdin; squares are a1 to h8.\n";
        return 0;
    }
    const long long now = timeNow();
    Profile profile;
    std::error_code fileError;
    if (std::filesystem::exists(saveFile, fileError)) {
        if (!loadProfile(saveFile, profile) && command != "import")
            return fail("Cannot read the save file. Import a known-good save to restore it.");
    } else if (fileError) return fail("Cannot access the save folder.");

    bool changed = false;
    // Ete pahvac xaxi zhamanaky verjacel e, ardyunqy grancum enq mek angam.
    if (profile.match && expire(*profile.match, now)) {
        award(profile, profile.match->winner);
        if (!saveProfile(saveFile, profile)) return fail("Could not save the time result.");
    }
    bool bot = argc > 2 && std::string(argv[2]) == "bot";
    if (command == "name" || command == "new") {
        std::string name;
        std::getline(std::cin, name);
        if (!name.empty() && name.back() == '\r') name.pop_back();
        if (!validName(name)) return fail("Name is too long or contains an invalid character.");
        if (command == "name") {
            if (name.find_first_not_of(' ') == std::string::npos) return fail("Enter a player name.");
            profile.name = name;
        } else {
            profile.guest = name.empty() ? "White" : name;
            profile.match = newGame(now);
        }
        changed = true;
    } else if (command == "bot-new" || command == "bot-full") {
        // Liarzheq xaxy sksvum e bolor qarerov, aranc zhamanachapi.
        profile.challenge = command == "bot-full" ? newGame(now) : challengeGame();
        profile.challenge->deadline = 0;
        bot = changed = true;
    } else if (command == "bot-step") {
        if (!profile.challenge || !botTurn(*profile.challenge, now)) return fail("It is not the bot's turn.");
        bot = changed = true;
    } else if (command == "move" && argc == 5 &&
              (bot || std::string(argv[2]) == "match")) {
        auto& game = bot ? profile.challenge : profile.match;
        if (!game) return fail("Start a game first.");
        if (game->winner != '.') return fail("This game has ended.");
        if (bot && game->turn != 'r') return fail("Wait for the bot's move.");
        if (!play(*game, readSquare(argv[3]), readSquare(argv[4]), now))
            return fail("That move is not allowed.");
        if (!bot && game->winner != '.') award(profile, game->winner);
        changed = true;
    } else if (command == "import") {
        if (!importProfile(profile)) return fail("Invalid save file. Your game was not replaced.");
        if (profile.match && expire(*profile.match, now)) award(profile, profile.match->winner);
        changed = true;
    } else if (command == "export") {
        if (!saveProfile(saveFile, profile)) return fail("Could not export the save.");
        std::ifstream in(saveFile, std::ios::binary);
        if (!in) return fail("Could not read the export.");
        std::cout << in.rdbuf();
        return 0;
    } else if (command != "state") return fail("Unknown command. Use checkers_backend help.");

    if (changed && !saveProfile(saveFile, profile)) return fail("Could not save the change.");
    printState(profile, bot ? profile.challenge : profile.match);
}
