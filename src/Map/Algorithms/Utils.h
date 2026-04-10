#pragma once
#include "../../Types/Vector2Int.h"
#include <algorithm>
#include <string>
#include <vector>
class Utils
{
  public:
    static std::vector<Vector2Int> GetPath(const Vector2Int &a, const Vector2Int &b, const Vector2Int *c);
    static std::string GetRandomFile(std::string directory);

  private:
    Utils() {}
};