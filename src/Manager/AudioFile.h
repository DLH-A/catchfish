#pragma once
#include <filesystem>
#include <fstream>
#include <limits>
#include <vector>

// raylib's narrow file APIs cannot open every Windows asset path.
inline std::vector<unsigned char> ReadAudioFile(const std::string &path) {
    std::ifstream in(std::filesystem::u8path(path), std::ios::binary | std::ios::ate);
    const auto size = in.tellg();
    if (size <= 0 || size > std::numeric_limits<int>::max())
        return {};
    std::vector<unsigned char> bytes(static_cast<size_t>(size));
    in.seekg(0);
    if (!in.read(reinterpret_cast<char *>(bytes.data()), size))
        return {};
    return bytes;
}
