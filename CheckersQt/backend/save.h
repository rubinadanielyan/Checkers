#pragma once
#include "checkers.h"
#include <filesystem>
#include <optional>

// Anunnery, yndhanur hashivy ev erku xaxeri pahvac vichaknery.
struct Profile {
    std::string name;
    std::string guest = "White";
    int redWins = 0, whiteWins = 0;
    std::optional<Game> match;
    std::optional<Game> challenge;
};

bool loadProfile(const std::filesystem::path& file, Profile& profile);
bool saveProfile(const std::filesystem::path& file, const Profile& profile);
bool validName(const std::string& text);
