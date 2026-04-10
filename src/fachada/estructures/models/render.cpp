#include "render.hpp"

namespace NM {
    Modelo::Modelo(char const* model) { static_cast<void>(model); }

    Modelo::Modelo(Modelo&& other) noexcept { static_cast<void>(other); }

    Modelo::~Modelo() = default;
}
