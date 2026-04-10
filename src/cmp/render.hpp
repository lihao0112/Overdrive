#pragma once
#include "../fachada/estructures/models/render.hpp"
#include "../Types/Vector3D.hpp"
#include <cstddef>

namespace CMP{
    struct render{
        NM::Modelo* model{};
        Vector3D scale{1.f, 1.f, 1.f};
        std::size_t color{};
        Vector3D position{ 0.f, 0.f, 0.f }, axis_of_rotation{ 0.f, 0.f, 0.f };
        float rotation{ 0.f };
    };
}
