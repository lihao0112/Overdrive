#pragma once
#include "render.hpp"
#include "gestor_de_recursos/resource_manager.hpp"
#include <memory>

namespace NM{
    struct miModelo : public Modelo{

        miModelo() = default;

        explicit miModelo(char const* model) : Modelo(model) { LoadModelo(model); }

        miModelo(const Modelo&) = delete;
        miModelo& operator=(const Modelo&) = delete;

        miModelo(Modelo&& other) noexcept : Modelo( static_cast<Modelo&&>(other) ) {}

        Modelo& operator=(Modelo&& other) noexcept override {
            static_cast<void>(other);
            return *this;
        }

        void LoadModelo(char const* model) override {
            UnLoadModelo();
            if (model == nullptr) {
                return;
            }
            resource_ = Resource_Manager::Instance().loadModel(model);
        }
        
        void GenCubeMeshModel(float a, float e, float i) override {
            static_cast<void>(a);
            static_cast<void>(e);
            static_cast<void>(i);
        }
        int getMeshCount() const override { 
            if (!resource_) return 0;
            return static_cast<int>(resource_->getMeshes().size());
        }
        const Modelo& getModel() const override { return *this; }
        
        ~miModelo() override { UnLoadModelo(); }
        void setModel(Modelo&& other) override { *this = static_cast<Modelo&&>(other); }

        const std::vector< Mesh*  >& getMeshes() const {
            return resource_->getMeshes();
        }

        const std::vector< Material* >& getMaterials() const {
            return resource_->getMaterials();
        }

        const std::vector< unsigned int >& getMeshMaterialIndices() const {
            return resource_->getMeshMaterialIndices();
        }


        private:
        
        void UnLoadModelo() override { resource_ = nullptr; }

        resource* resource_ { nullptr };
    };
}
