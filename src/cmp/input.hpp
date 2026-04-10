#pragma once

#include "../fachada/estructures/inputs/Key.hpp"
#include "../fachada/factory/factoria.hpp"
#include <memory>

namespace CMP{
    struct input{
       std::unique_ptr< NM::Key > teclas{ NM::factory{}.CreateKeys( ) };
    };
}