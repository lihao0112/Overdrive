#pragma once

#include "../Types/Vector2.hpp"
#include "../Types/Vector3D.hpp"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

struct FileVariable
{
    std::string name;
    std::string type;  // "", "int", "float", "bool", "list,int", etc.
    std::string value; // raw value inside ()
    std::string GetValue(bool decoded = true) const
    {
        if (!decoded)
        {
            return value;
        }
        return Decode(value);
    }
    static std::string Decode(const std::string &input)
    {
        std::string result = input;

        // helper lambda to replace all occurrences
        auto ReplaceAll = [](std::string &str, const std::string &from, const std::string &to)
        {
            size_t pos = 0;
            while ((pos = str.find(from, pos)) != std::string::npos)
            {
                str.replace(pos, from.size(), to);
                pos += to.size(); // move past the inserted text
            }
        };
        ReplaceAll(result, "<ob>", "(");
        ReplaceAll(result, "<cb>", ")");
        ReplaceAll(result, "<comma>", ",");
        return result;
    }
    static std::string Encode(const std::string &input)
    {
        std::string result = input;
        size_t pos = 0;

        // Replace '(' -> <ob>
        while ((pos = result.find('(', pos)) != std::string::npos)
        {
            result.replace(pos, 1, "<ob>");
            pos += 4;
        }

        // Replace ')' -> <cb>
        pos = 0;
        while ((pos = result.find(')', pos)) != std::string::npos)
        {
            result.replace(pos, 1, "<cb>");
            pos += 4;
        }

        // Replace ',' -> <comma>
        pos = 0;
        while ((pos = result.find(',', pos)) != std::string::npos)
        {
            result.replace(pos, 1, "<comma>");
            pos += 7;
        }

        return result;
    }
};

struct FileObject
{
    int32_t id = 0;
    std::string name;
    std::vector<FileVariable> variables;

    // =============================================================================================================================
    // SETTERS
    // =============================================================================================================================
    void Set(const std::string &varName, const std::string &v) { SetOrCreate(varName, "string", v); }
    void Set(const std::string &varName, int v) { SetOrCreate(varName, "int", std::to_string(v)); }
    void Set(const std::string &varName, float v) { SetOrCreate(varName, "float", std::to_string(v)); }
    void Set(const std::string &varName, bool v) { SetOrCreate(varName, "bool", v ? "true" : "false"); }
    void Set(const std::string &varName, const std::vector<int> &list) { SetOrCreate(varName, "list,int", Join(list)); }
    void Set(const std::string &varName, const std::vector<float> &list) { SetOrCreate(varName, "list,float", Join(list)); }
    void Set(const std::string &varName, const std::vector<bool> &list)
    {
        std::vector<std::string> s;
        for (bool b : list)
            s.push_back(b ? "true" : "false");
        SetOrCreate(varName, "list,bool", Join(s));
    }
    void Set(const std::string &varName, const std::vector<std::string> &list) { SetOrCreate(varName, "list", Join(list)); }
    void Set(const std::string &varName, Vector3D &v)
    {
        std::ostringstream ss;
        ss << v.x_ << "," << v.y_ << "," << v.z_;
        SetOrCreate(varName, "Vector3D", ss.str());
    }
    void Set(const std::string &varName, Vector2D &v)
    {
        std::ostringstream ss;
        ss << v.x_ << "," << v.y_;
        SetOrCreate(varName, "Vector2D", ss.str());
    }

    // ===========================================================================
    // GETTERS
    // ===========================================================================
    std::string GetRaw(const std::string &varName)
    {
        const FileVariable *v = Find(varName);
        if (!v)
            throw std::runtime_error("Variable '" + varName + "' not found.");
        return v->GetValue(true);
    }
    template <typename T> T Get(const std::string &varName) const
    {
        const FileVariable *v = Find(varName);
        if (!v)
            throw std::runtime_error("Variable '" + varName + "' not found.");

        // string
        if constexpr (std::is_same_v<T, std::string>)
        {
            if (v->type != "string" && !v->type.empty())
                throw std::runtime_error("Variable '" + varName + "' is not a string.");
            return v->GetValue(true);
        }
        // int
        else if constexpr (std::is_same_v<T, int>)
        {
            if (v->type != "int")
                throw std::runtime_error("Variable '" + varName + "' is not an int.");
            return std::stoi(v->value);
        }
        // float
        else if constexpr (std::is_same_v<T, float>)
        {
            if (v->type != "float")
                throw std::runtime_error("Variable '" + varName + "' is not a float.");
            return std::stof(v->value);
        }
        // bool
        else if constexpr (std::is_same_v<T, bool>)
        {
            if (v->type != "bool")
                throw std::runtime_error("Variable '" + varName + "' is not a bool.");
            return v->value == "true";
        }
        // Vector3D
        else if constexpr (std::is_same_v<T, Vector3D>)
        {
            if (v->type != "Vector3D")
                throw std::runtime_error("Variable '" + varName + "' is not a Vector3D.");
            std::vector<float> vals = ParseList<float>(v->value);
            if (vals.size() != 3)
                throw std::runtime_error("Vector3D must have 3 elements.");
            return Vector3D{vals[0], vals[1], vals[2]};
        }
        // Vector2D
        else if constexpr (std::is_same_v<T, Vector3D>)
        {
            if (v->type != "Vector2D")
                throw std::runtime_error("Variable '" + varName + "' is not a Vector2D.");
            std::vector<float> vals = ParseList<float>(v->value);
            if (vals.size() != 2)
                throw std::runtime_error("Vector2D must have 2 elements.");
            return Vector2D{vals[0], vals[1]};
        }
        // list<int>
        else if constexpr (std::is_same_v<T, std::vector<int>>)
        {
            if (v->type != "list,int")
                throw std::runtime_error("Variable '" + varName + "' is not a list<int>.");
            return ParseList<int>(v->value);
        }
        // list<float>
        else if constexpr (std::is_same_v<T, std::vector<float>>)
        {
            if (v->type != "list,float")
                throw std::runtime_error("Variable '" + varName + "' is not a list<float>.");
            return ParseList<float>(v->value);
        }
        // list<bool>
        else if constexpr (std::is_same_v<T, std::vector<bool>>)
        {
            if (v->type != "list,bool")
                throw std::runtime_error("Variable '" + varName + "' is not a list<bool>.");
            std::vector<std::string> s = ParseList<std::string>(v->value);
            std::vector<bool> result;
            for (auto &x : s)
                result.push_back(x == "true");
            return result;
        }
        // list<string>
        else if constexpr (std::is_same_v<T, std::vector<std::string>>)
        {
            if (v->type != "list")
                throw std::runtime_error("Variable '" + varName + "' is not a list of strings.");
            return ParseList<std::string>(v->value);
        }
        else
        {
            throw std::runtime_error("Unsupported type requested for variable '" + varName + "'");
        }
    }
    bool Has(const std::string &name) const
    {
        for (auto &v : variables)
            if (v.name == name)
                return true;
        return false;
    }
    std::string GetRaw()
    {
        std::ostringstream ss;

        ss << "{\n";
        ss << "   _name = (" << name << ")\n";

        for (const auto &var : variables)
        {
            ss << "   " << var.name << " = ";
            if (!var.type.empty())
                ss << "<" << var.type << ">";
            ss << "(" << var.value << ")\n";
        }

        ss << "}\n";

        return ss.str();
    }

  private:
    void SetOrCreate(const std::string &name, const std::string &type, const std::string &value)
    {
        for (auto &v : variables)
        {
            if (v.name == name)
            {
                v.type = type;
                if (type == "list")
                {
                    v.value = value;
                }
                else
                {
                    v.value = FileVariable::Encode(value);
                }
                return;
            }
        }

        variables.push_back({name, type, value});
    }

    FileVariable *Find(const std::string &name)
    {
        for (auto &v : variables)
            if (v.name == name)
                return &v;
        return nullptr;
    }

    const FileVariable *Find(const std::string &name) const
    {
        for (const auto &v : variables)
            if (v.name == name)
                return &v;
        return nullptr;
    }

    template <typename T> static std::vector<T> ParseList(const std::string &s)
    {
        std::vector<T> result;
        std::stringstream ss(s);
        std::string item;

        while (std::getline(ss, item, ','))
        {
            // Trim spaces
            item.erase(item.begin(), std::find_if(item.begin(), item.end(), [](unsigned char ch) { return !std::isspace(ch); }));
            item.erase(std::find_if(item.rbegin(), item.rend(), [](unsigned char ch) { return !std::isspace(ch); }).base(),
                       item.end());

            if (item.empty())
                continue;

            std::stringstream conv(item);
            T val;
            if constexpr (std::is_same_v<T, std::string>)
                val = FileVariable::Decode(item);
            else
                conv >> val;
            result.push_back(val);
        }

        return result;
    }

    template <typename T> static std::string Join(const std::vector<T> &list)
    {
        std::ostringstream ss;
        std::string strValue;
        for (size_t i = 0; i < list.size(); ++i)
        {
            if constexpr (std::is_same_v<T, bool>)
            {
                ss << (list[i] ? "true" : "false");
            }
            else
            {
                std::ostringstream tmp;
                tmp << list[i]; // convert number or string to string
                strValue = tmp.str();
                ss << FileVariable::Encode(strValue);
            }

            if (i + 1 < list.size())
                ss << ",";
        }
        return ss.str();
    }
};

struct File
{
    std::vector<FileObject> objects;
    std::string path{};

    bool LoadWithData(const std::string &content)
    {
        if (content.size() == 0)
        {
            return false;
        }
        std::string newContent{};
        bool readingVar = false;
        objects.clear();
        std::string line{};
        FileObject current{};
        bool inside = false;
        int32_t idCounter = 0;
        for (int i = 0; i < content.size(); i++)
        {
            if (content[i] == ')')
            {
                readingVar = false;
            }
            if (readingVar)
            {
                if (content[i] == '\n')
                {
                    newContent.push_back('\\');
                }
                else
                {
                    newContent.push_back(content[i]);
                }
            }
            else
            {
                newContent.push_back(content[i]);
            }
            if (content[i] == '(')
            {
                readingVar = true;
            }
        }
        std::istringstream stream(newContent);
        while (std::getline(stream, line))
        {
            Trim(line);
            if (line.empty())
                continue;
            if (line == "{")
            {
                inside = true;
                current = FileObject{};
                current.id = idCounter++;
                continue;
            }
            if (line == "}")
            {
                inside = false;
                objects.push_back(current);
                continue;
            }
            if (inside)
                ParseVar(line, current);
        }
        return true;
    }
    bool Load(const std::string &path)
    {
        std::ifstream file(path);
        if (!file.is_open())
            return false;
        this->path = path;
        std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        LoadWithData(content);
        return true;
    }
    bool Save(const std::string &path)
    {
        std::ofstream file(path);
        if (!file.is_open())
            return false;
        for (const auto &obj : objects)
        {
            file << "{\n";
            file << "   _name = (" << obj.name << ")\n";
            for (const auto &var : obj.variables)
            {
                file << "   " << var.name << " = ";
                if (!var.type.empty() && var.type != "string")
                    file << "<" << var.type << ">";
                file << "(" << var.value << ")\n";
            }
            file << "}\n";
        }
        return true;
    }
    bool Save()
    {
        std::ofstream file(path);
        if (!file.is_open())
            return false;
        for (const auto &obj : objects)
        {
            file << "{\n";
            file << "   _name = (" << obj.name << ")\n";
            for (const auto &var : obj.variables)
            {
                file << "   " << var.name << " = ";
                if (!var.type.empty() && var.type != "string")
                    file << "<" << var.type << ">";
                file << "(" << var.value << ")\n";
            }
            file << "}\n";
        }
        return true;
    }
    FileObject *GetObject(const std::string &&name)
    {
        for (int i = 0; i < objects.size(); i++)
        {
            if (objects[i].name == name)
            {
                return &objects[i];
            }
        }
        return nullptr;
    }
    FileObject *GetObject(int index)
    {
        if (index >= 0 && index < objects.size())
        {

            return &objects[index];
        }
        return nullptr;
    }

  private:
    static void ParseVar(const std::string &line, FileObject &obj)
    {
        size_t eq = line.find('=');
        if (eq == std::string::npos)
            return;
        std::string left = line.substr(0, eq);
        std::string right = line.substr(eq + 1);
        Trim(left);
        Trim(right);
        ExtractNewLine(right);
        if (left == "_name")
        {
            obj.name = ExtractValue(right);
            return;
        }
        FileVariable var;
        var.name = left;
        ExtractTypeAndValue(right, var.type, var.value);
        obj.variables.push_back(var);
    }
    static void ExtractTypeAndValue(const std::string &input, std::string &outType, std::string &outValue)
    {
        size_t typeStart = input.find('<');
        size_t typeEnd = input.find('>');
        size_t openParen = input.find('(');
        size_t closeParen = input.rfind(')');
        if (openParen == std::string::npos || closeParen == std::string::npos)
            return;
        if (typeStart != std::string::npos && typeEnd != std::string::npos)
            outType = input.substr(typeStart + 1, typeEnd - typeStart - 1);
        else
            outType = "";
        outValue = input.substr(openParen + 1, closeParen - openParen - 1);
    }
    static std::string ExtractValue(const std::string &input)
    {
        size_t openParen = input.find('(');
        size_t closeParen = input.rfind(')');
        if (openParen == std::string::npos || closeParen == std::string::npos)
            return "";
        return input.substr(openParen + 1, closeParen - openParen - 1);
    }
    static void Trim(std::string &s)
    {
        s.erase(s.begin(), std::find_if(s.begin(), s.end(), [](unsigned char ch) { return !std::isspace(ch); }));
        s.erase(std::find_if(s.rbegin(), s.rend(), [](unsigned char ch) { return !std::isspace(ch); }).base(), s.end());
    }
    static void ExtractNewLine(std::string &s) { std::replace(s.begin(), s.end(), '\\', '\n'); }
};
