#pragma once
#include "ModelData.h"
#include <filesystem>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include <vector>

namespace fs = std::filesystem;

class ModelLib
{
  public:
    // Store models as unique_ptr to avoid copying
    std::vector<std::unique_ptr<ModelData>> models;

    // Load a single model

    // Load all models (implementation left for cpp)
    void LoadAll();

    void UnloadAll();

    // Get model by name
    ModelData *Get(const std::string &name)
    {
        for (auto &model : models)
        {
            if (model->name == name)
                return model.get();
        }
        return nullptr;
    }

    // Get a random model by name list
    ModelData *GetRandom(std::initializer_list<std::string> names)
    {
        if (names.size() == 0)
            return nullptr;

        static std::mt19937 gen(std::random_device{}());
        std::uniform_int_distribution<> dist(0, names.size() - 1);

        auto it = names.begin();
        std::advance(it, dist(gen));

        return Get(*it);
    }

    // Get a random model from a directory
    ModelData *GetRandom(const std::string &directory, const std::string &extension)
    {
        std::vector<std::string> filenames;

        // Iterate directory
        for (const auto &entry : fs::directory_iterator(directory))
        {
            if (!entry.is_regular_file())
                continue;

            // Check extension
            if (entry.path().extension() == extension)
            {
                filenames.push_back(entry.path().stem().string()); // filename without extension
            }
        }

        if (filenames.empty())
            return nullptr;

        // Pick random file name
        static std::mt19937 gen(std::random_device{}());
        std::uniform_int_distribution<> dist(0, filenames.size() - 1);
        std::string randomName = filenames[dist(gen)];

        // Return loaded model by name
        return Get(randomName);
    }

    std::vector<ModelData *> GetAll(const std::string &directory, const std::string &extension)
    {
        std::vector<ModelData *> results;

        for (const auto &entry : fs::directory_iterator(directory))
        {
            if (!entry.is_regular_file())
                continue;

            // Check extension
            if (entry.path().extension() == extension)
            {
                std::string name = entry.path().stem().string();

                ModelData *model = Get(name);
                if (model)
                    results.push_back(model);
            }
        }

        return results;
    }

    const std::string GetRandomDirectory(const std::string &directory, const std::string &bannedDir = "")
    {
        namespace fs = std::filesystem;

        std::vector<std::string> subdirs;

        // Collect first-level subdirectories
        for (const auto &entry : fs::directory_iterator(directory))
        {
            if (entry.is_directory())
            {
                std::string path = entry.path().string();

                // Skip banned directory if it matches
                if (!bannedDir.empty() && path == bannedDir)
                    continue;

                subdirs.push_back(path);
            }
        }

        // If no valid subdirectories found, return empty string
        if (subdirs.empty())
            return "";

        // Random generator
        static std::random_device rd;
        static std::mt19937 gen(rd());
        std::uniform_int_distribution<> dist(0, subdirs.size() - 1);

        return subdirs[dist(gen)];
    }
    
    // Versión que acepta un RNG externo para generación determinista
    const std::string GetRandomDirectory(const std::string &directory, std::mt19937& externalRng, const std::string &bannedDir = "")
    {
        namespace fs = std::filesystem;

        std::vector<std::string> subdirs;

        // Collect first-level subdirectories
        for (const auto &entry : fs::directory_iterator(directory))
        {
            if (entry.is_directory())
            {
                std::string path = entry.path().string();

                // Skip banned directory if it matches
                if (!bannedDir.empty() && path == bannedDir)
                    continue;

                subdirs.push_back(path);
            }
        }

        // If no valid subdirectories found, return empty string
        if (subdirs.empty())
            return "";

        // Usar el RNG externo
        std::uniform_int_distribution<> dist(0, subdirs.size() - 1);
        return subdirs[dist(externalRng)];
    }

    ModelLib(int maxModels) { models.reserve(maxModels); }

  private:
    void Load(std::unique_ptr<ModelData> modelData) { models.push_back(std::move(modelData)); }

    std::vector<std::string> GetFilesRecursive(const std::string &directory, const std::vector<std::string> &extensions);
};