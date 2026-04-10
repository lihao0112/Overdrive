#pragma once
#include "../Types/Vector3D.hpp"
#include <iostream>
#include <string>

class ModelInstance
{
  public:
    std::string dataPath_;
    std::string name_;
    Vector3D position_;
    Vector3D euler_rotation_;
    Vector3D scale_;

    // Constructor
    ModelInstance(const std::string &dataPath = "", const Vector3D &position = Vector3D(), const Vector3D &euler_rotation = Vector3D(),
                  const Vector3D &scale = Vector3D(1, 1, 1))
        : dataPath_(dataPath), name_(ExtractName(dataPath)), position_(position), euler_rotation_(euler_rotation), scale_(scale)
    {
    }

    // Print method to display all data
    void Print() const
    {
        std::cout << "[ModelInstance] {" << std::endl;
        std::cout << "  Data Path: " << dataPath_ << std::endl;
        std::cout << "  Position: " << position_ << std::endl;
        std::cout << "  Scale: " << scale_ << std::endl;
        std::cout << "  Rotation (Euler): " << euler_rotation_ << std::endl;
        std::cout << "}" << std::endl;
    }

  private:
    static std::string ExtractName(const std::string &path)
    {
        size_t pos = path.find_last_of("/\\");
        std::string name = (pos == std::string::npos) ? path : path.substr(pos + 1);
        size_t dot = name.rfind('.');
        return (dot == std::string::npos) ? name : name.substr(0, dot);
    }
};
