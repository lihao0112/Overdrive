#include "ModelLib.h"
#include <filesystem>
#include <fstream>
#include <string>
#include <unordered_set>
#include <vector>

namespace fs = std::filesystem;

void ModelLib::LoadAll()
{

    if (models.size() > 0)
    {
        return;
    }

    std::vector<std::string> objFilePaths = GetFilesRecursive("Assets", {".obj", ".glb"});
    std::unordered_set<std::string> uniqueNames;

    int i = 0;

    for (const auto &filePath : objFilePaths)
    {

        std::filesystem::path p(filePath);
        std::string filename = p.filename().string();

        if (uniqueNames.find(filename) != uniqueNames.end())
        {
            std::cout << "DUPLICATED NAME DETECTED: " << filename << "\n";
        }
        else
        {
            uniqueNames.insert(filename);
        }

        Load(std::make_unique<ModelData>(filePath));

        i++;
    }
}
void ModelLib::UnloadAll() { models.clear(); }

// void ModelLib::Load(const ModelData &modelData) { models.push_back(modelData); }

/*ModelData *ModelLib::Get(std::string name)
{
    for (auto &model : models)
    {
        if (model.name == name)
        {
            return &model;
        }
    }
    return nullptr;
}*/

std::vector<std::string> ModelLib::GetFilesRecursive(const std::string &directory, const std::vector<std::string> &extensions)
{
    std::vector<std::string> files;

    for (const auto &entry : fs::recursive_directory_iterator(directory))
    {
        if (!entry.is_regular_file())
            continue;

        std::string ext = entry.path().extension().string();

        for (const auto &e : extensions)
        {
            if (ext == e)
            {
                files.push_back(entry.path().string());
                break;
            }
        }
    }
    return files;
}
