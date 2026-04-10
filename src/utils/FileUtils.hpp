#pragma once

#include <fstream>
#include <string>
#include <vector>
#include <stdexcept>

class FileUtils
{
public:
    static void WriteText(const std::string& path, const std::string& content)
    {
        std::ofstream file(path);
        if (!file.is_open())
            throw std::runtime_error("Failed to open file for writing: " + path);

        file << content;
    }

    static std::string ReadText(const std::string& path)
    {
        std::ifstream file(path);
        if (!file.is_open())
            throw std::runtime_error("Failed to open file for reading: " + path);

        std::string content(
            (std::istreambuf_iterator<char>(file)),
            std::istreambuf_iterator<char>()
        );

        return content;
    }
    static void WriteBinary(const std::string& path, const std::vector<char>& data)
    {
        std::ofstream file(path, std::ios::binary);
        if (!file.is_open())
            throw std::runtime_error("Failed to open file for binary writing: " + path);

        file.write(data.data(), data.size());
    }

    static std::vector<char> ReadBinary(const std::string& path)
    {
        std::ifstream file(path, std::ios::binary);
        if (!file.is_open())
            throw std::runtime_error("Failed to open file for binary reading: " + path);

        file.seekg(0, std::ios::end);
        size_t size = file.tellg();
        file.seekg(0, std::ios::beg);

        std::vector<char> buffer(size);
        file.read(buffer.data(), size);

        return buffer;
    }
    static bool Exists(const std::string& path)
    {
        std::ifstream file(path);
        return file.good();
    }
};
