#include "factoria.hpp"
#include "../render.hpp"
#include "../miRender.hpp"
#include "../inputs/miInput.hpp"
#include "../inputs//raylibInput.hpp"
#include "../estructures/inputs/miKey.hpp"
#include "../estructures/inputs/raylibKey.hpp"
#include "../camera/miCamera.hpp"
#include "../camera/raylibCamara.hpp"
#include "../estructures/models/miRender.hpp"
#include "../estructures/models/raylibRender.hpp"
#include <memory>

namespace NM {
    std::unique_ptr<NM::NeverMind> factory::CreateRenderer(
        char const* window_title, uint32_t w, uint32_t h
    ) {
        
        switch (API) {
            case Type::Raylib:
                return std::make_unique<Render>(window_title, w, h);
            
            case Type::MyEngine:
                return std::make_unique<miRender>(window_title, w, h);
        }

        return nullptr;
    }

    std::unique_ptr< input > factory::CreateInput(
    ) {
        
        switch (API) {
            case Type::Raylib:
                return std::make_unique< Teclado >( );
            
            case Type::MyEngine:
                return std::make_unique< miTeclado >( );
        }

        return nullptr;
    }

    std::unique_ptr< Key > factory::CreateKeys(
    ) {
       
        switch (API) {
            case Type::Raylib:
                return std::make_unique< raylibKey >( );
            
            case Type::MyEngine:
                return std::make_unique< miKey >( );
        }

        return nullptr;
    }

    std::unique_ptr< Camera > factory::CreateCamera(
    ) {
        
        switch (API) {
            case Type::Raylib:
                return std::make_unique< raylibCamera >( );
            
            case Type::MyEngine:
                return std::make_unique< miCamera >( );
        }

        return nullptr;
    }

    std::unique_ptr< Modelo > factory::CreateModel(
        char const* model_path
    ) {
        
        switch (API) {
            case Type::Raylib:
                return std::make_unique<raylibModelo>(model_path);

            case Type::MyEngine:
                return std::make_unique<miModelo>(model_path);
        }

        return nullptr;
    }
}
