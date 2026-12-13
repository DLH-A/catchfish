#pragma once
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <limits>

class TurretProgress {
    int points_ = 0;
    int unlockedLevel_ = 1;
    std::filesystem::path path_;

  public:
    static constexpr int maxLevel = 7;
    static constexpr int upgradeCost = 100;

    explicit TurretProgress(const std::filesystem::path &path) : path_(path) {
        std::ifstream file(path_);
        int points, level;
        if (file >> points >> level && points >= 0 && level >= 1 && level <= maxLevel) {
            points_ = points;
            unlockedLevel_ = level;
        }
    }

    int points() const { return points_; }
    int unlockedLevel() const { return unlockedLevel_; }

    void award(int catches) {
        points_ += std::clamp(catches, 0, std::numeric_limits<int>::max() - points_);
    }

    bool canUnlock(int level) const {
        return level == unlockedLevel_ + 1 && level <= maxLevel && points_ >= upgradeCost;
    }

    bool unlock(int level) {
        if (!canUnlock(level))
            return false;
        points_ -= upgradeCost;
        unlockedLevel_ = level;
        return true;
    }

    bool save() const {
        auto temporary = path_;
        temporary += ".tmp";
        std::ofstream file(temporary, std::ios::trunc);
        file << points_ << ' ' << unlockedLevel_ << '\n';
        file.close();
        if (!file)
            return false;
        std::error_code error;
        std::filesystem::rename(temporary, path_, error);
        return !error;
    }
};
