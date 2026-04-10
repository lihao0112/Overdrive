#pragma once
#include "../fachada/factory/factoria.hpp"
#include "ModelInstance.h"
#include <memory>
#include <string>

class ModelData
{
  public:
    std::string name;
    ModelInstance instance;
    std::unique_ptr<NM::Modelo> modelOwner;
    NM::Modelo& model;

    explicit ModelData(const std::string& path, const Vector3D &position = Vector3D(),
                       const Vector3D &eulerRotation = Vector3D(), const Vector3D &scale = Vector3D(1, 1, 1))
        : name(ExtractName(path)), instance(path, position, eulerRotation, scale),
          modelOwner(NM::factory{}.CreateModel(path.c_str())), model(*modelOwner)
    {}

    const Vector3D &GetEulerRotation() const
    {
        return instance.euler_rotation_;
    }

    // Delete copy operations (Model cannot be copied)
    ModelData(const ModelData&) = delete;
    ModelData& operator=(const ModelData&) = delete;
    ModelData(ModelData&&) = delete;
    ModelData& operator=(ModelData&&) = delete;

  private:
    static std::string ExtractName(const std::string& path)
    {
        size_t pos = path.find_last_of("/\\");
        std::string name = (pos == std::string::npos) ? path : path.substr(pos + 1);
        size_t dot = name.rfind('.');
        return (dot == std::string::npos) ? name : name.substr(0, dot);
    }
};
