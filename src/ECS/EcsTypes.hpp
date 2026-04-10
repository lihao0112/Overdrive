#pragma once
#include <cstdint>
struct EcsTypes
{
    using id_type = std::int32_t;
    using index_type = std::int32_t;
    using id_gen_type = std::int32_t;

    struct key_type
    {
        id_type id{-1};
        index_type index{};
    };
};