#include "Utils.h"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <random>

namespace fs = std::filesystem;

std::vector<Vector2Int> Utils::GetPath(const Vector2Int &a, const Vector2Int &b, const Vector2Int *c)
{
    int minX = std::min(a.getX(), b.getX());
    int minY = std::min(a.getY(), b.getY());

    int selectedY;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> distAB(0, 1);

    if (c == nullptr)
    {
        selectedY = (distAB(gen) == 0) ? a.getY() : b.getY();
    }
    else
    {
        selectedY = (c->getY() == b.getY())   ? a.getY()
                    : (c->getX() == b.getX()) ? b.getY()
                                              : ((distAB(gen) == 0) ? a.getY() : b.getY());
    }

    int selectedX = (selectedY == a.getY()) ? b.getX() : a.getX();
    int sizeX = std::abs(a.getX() - b.getX()) + 1;
    int sizeY = std::abs(a.getY() - b.getY()) + 1;

    std::vector<Vector2Int> path;
    path.reserve(sizeX + sizeY);

    for (int x = minX; x < minX + sizeX; x++)
    {
        path.emplace_back(x, selectedY);
    }

    for (int y = minY; y < minY + sizeY; y++)
    {
        path.emplace_back(selectedX, y);
    }

    return path;
}

std::string Utils::GetRandomFile(std::string directory)
{
    fs::path dirPath(directory);

    if (!fs::exists(dirPath) || !fs::is_directory(dirPath))
    {
        throw std::runtime_error("Directory does not exist: " + directory);
    }

    std::vector<fs::path> files;

    for (const auto &entry : fs::directory_iterator(dirPath))
    {
        if (entry.is_regular_file())
        {
            files.push_back(entry.path());
        }
    }

    if (files.empty())
    {
        throw std::runtime_error("No files in directory: " + directory);
    }

    std::random_device rd;
    std::mt19937 gen(rd());

    // FIX: size_t-based distribution → no narrowing conversion
    std::uniform_int_distribution<std::size_t> dist(0, files.size() - 1);

    fs::path selectedFile = files[dist(gen)];
    return fs::relative(selectedFile).string();
}
