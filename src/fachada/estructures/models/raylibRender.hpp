#pragma once

#include "render.hpp"
#include <raylib.h>
#include <utility>

namespace NM{
    struct raylibModelo : public Modelo{

        raylibModelo() = default;

        explicit raylibModelo(char const* model) : model_{ LoadModel(model) } {}

        raylibModelo(const raylibModelo&) = delete;
        raylibModelo& operator=(const raylibModelo&) = delete;

        raylibModelo(raylibModelo&& other) noexcept : model_(other.model_) {
            other.model_ = {};
        }

        raylibModelo& operator=(raylibModelo&& other) noexcept {
            if (this != &other) {
                UnLoadModelo();
                model_ = other.model_;
                other.model_ = {};
            }
            return *this;
        }

        raylibModelo& operator=(Modelo&& other) noexcept override {
            auto* as_raylib = dynamic_cast<raylibModelo*>(&other);
            if (as_raylib == nullptr) {
                UnLoadModelo();
                return *this;
            }
            return (*this = std::move(*as_raylib));
        }

        void LoadModelo(char const* model) override {
            UnLoadModelo();
            model_ = LoadModel(model);
        }
        
        void GenCubeMeshModel(float a, float e, float i) override {
            UnLoadModelo();
            model_ = LoadModelFromMesh(GenMeshCube(a, e, i));
        }
        int getMeshCount() const override { return model_.meshCount; }
        const Modelo& getModel() const override { return *this; }
        const Model& rawModel() const { return model_; }
        
        ~raylibModelo() override { UnLoadModelo(); }
        void setModel(Modelo&& other) override { *this = static_cast<Modelo&&>(other); }

        private:
        
        void UnLoadModelo() override {
            if (model_.meshCount > 0) {
                UnloadModel(model_);
                model_ = {};
            }
        }


        Model model_{};
    };
}
