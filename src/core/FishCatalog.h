#pragma once
#include <array>

struct FishSpecies {
    const char *image;
    int sheetFrames, swimFrames;
    float width, speed;
    int hp, reward, weight;
    const char *name, *englishName;
    const char *description, *englishDescription;
};

namespace FishCatalog {
inline constexpr float swimFps = 5.f;
inline constexpr char goldShaderPath[] = "assets/shaders/golden_shark.fs";
inline constexpr std::array<FishSpecies, 5> ordinary{
    {{"images/fish_small.png", 8, 4, 54, 105, 2, 10, 30, "小丑鱼", "Clownfish",
      "橙白条纹的小鱼，偶尔成群穿过珊瑚礁。", "An orange reef fish that sometimes travels in schools."},
     {"images/fish_fast.png", 8, 4, 45, 165, 3, 15, 20, "黄鳍快鱼", "Goldfin",
      "体型小巧，游速最快，也会结队出现。", "The fastest swimmer. Look for groups darting past."},
     {"images/fish_medium.png", 8, 4, 82, 85, 10, 30, 30, "蓝吊鱼", "Blue tang",
      "蓝色鱼身配着金黄尾鳍，在礁石间缓缓巡游。", "A blue reef fish with a bright yellow tail."},
     {"images/fish_large.png", 12, 8, 236, 58, 15, 50, 15, "锤头鲨", "Hammerhead",
      "宽阔的头部很容易辨认，身形庞大，游速较慢。",
      "A broad-headed shark that cruises slowly across the reef."},
     {"images/fish_rare.png", 10, 6, 130, 69, 20, 100, 5, "红壳海龟", "Reef turtle",
      "划动前肢缓缓前行，出现较少，生命值最高。", "A rare, slow paddler with the most health."}}};

inline constexpr auto goldenShark = [] {
    auto shark = ordinary[3];
    shark.reward *= 2;
    shark.weight = 0;
    shark.name = "黄金鲨";
    shark.englishName = "Golden shark";
    shark.description = "特殊事件中现身，金色鳞光闪动，奖励是锤头鲨的两倍。";
    shark.englishDescription = "An event shark worth twice a regular hammerhead.";
    return shark;
}();
inline constexpr size_t goldIndex = ordinary.size();
inline constexpr size_t count = ordinary.size() + 1;
inline constexpr const FishSpecies &at(size_t index) {
    return index == goldIndex ? goldenShark : ordinary[index];
}
} // namespace FishCatalog
