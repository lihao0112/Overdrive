#pragma once

#include "resource/Resource_Type/Material/MaterialResource.hpp"
#include "resource/Resource_Type/Texture/TextureResource.hpp"
#include "resource/resource.hpp"

#include <memory>
#include <string>

namespace NM {
    struct Resource_Manager {
        resource* loadModel(const std::string& filePath);
        static Resource_Manager& Instance();

        const std::vector< std::unique_ptr< Texture   > >& getTextures() const;
        void push_back_textures( std::unique_ptr< Texture >&& theTexture );

        const std::vector< std::unique_ptr< Material   > >& getMaterials() const;

        Resource_Manager( const Resource_Manager& ) = delete;
        Resource_Manager( const Resource_Manager&& ) = delete;
        Resource_Manager& operator= ( const Resource_Manager& ) = delete;
        Resource_Manager& operator= ( Resource_Manager&& ) = delete;

    private:
        Resource_Manager() = default;
        
        std::vector< std::unique_ptr< resource  > > allResources_;
        std::vector< std::unique_ptr< Mesh      > > allMeshes_;
        std::vector< std::unique_ptr< Material  > > allMaterials_;
        std::vector< std::unique_ptr< Texture   > > allTextures_;
    };
}
