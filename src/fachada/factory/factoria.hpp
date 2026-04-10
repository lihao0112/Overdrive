#pragma once
#include <memory>
#include "../NeverMind.hpp"
#include "../inputs/input.hpp"
#include "../estructures/inputs/Key.hpp"
#include "../camera/Camera.hpp"
#include "../estructures/models/render.hpp"

//#include "MyEngineRenderer.hpp" todavia no esta creado


namespace NM {
    enum class Type {
        Raylib,
        MyEngine //cambiar por nuestro motor cuando lo hagamos
    };

    struct factory {
        std::unique_ptr<NM::NeverMind> CreateRenderer(
            char const* window_title,
            uint32_t w,
            uint32_t h
        );

        std::unique_ptr< input > CreateInput();
        
        std::unique_ptr< Key > CreateKeys();

        std::unique_ptr< Camera > CreateCamera();

        std::unique_ptr< Modelo > CreateModel(
            char const* model_path
        );
        private:
        Type API { Type::MyEngine };
    };
}
