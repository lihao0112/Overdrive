#pragma once

#include "Resource_Type/Mesh/MehsResource.hpp"
#include "Resource_Type/Material/MaterialResource.hpp"
#include "Resource_Type/Texture/TextureResource.hpp"

#include <memory>
#include <string>
#include <vector>


#include <filesystem>

namespace NM {
    struct resource{
        resource() = delete;
        resource( 
            const std::string& filePath, 
            std::vector< std::unique_ptr< Mesh  > >& allMeshes_,
            std::vector< std::unique_ptr< Material  > >& allMaterials_, 
            std::vector< std::unique_ptr< Texture   > >& allTextures_ );


        // Estos getter podrian ser constexpr
        const std::vector< Mesh*  >& getMeshes() const; 
        const std::vector< Material* >& getMaterials() const;
        const std::vector< Texture*  >& getTextures() const;
        const std::vector< unsigned int >& getMeshMaterialIndices() const;

        const std::string resourcePath{ "" };

        private:
        void loadFile( 
            const std::string& filePath, 
            std::vector< std::unique_ptr< Mesh  > >& allMeshes_,
            std::vector< std::unique_ptr< Material  > >& allMaterials_, 
            std::vector< std::unique_ptr< Texture   > >& allTextures_  );

        std::vector< Mesh*       > meshes_;
        std::vector< Material*      > materials_;
        std::vector< Texture*    > textures_;
        std::vector< unsigned int > meshMaterialIndices_;

        

        
        //static std::vector< std::shared_ptr< Material  > > allMaterials_;
        //static std::vector< std::shared_ptr< Texture   > > allTextures_;

        std::vector< std::unique_ptr< Material > >::iterator isSameMaterial( const std::unique_ptr< Material >& newMaterial, std::vector< std::unique_ptr< Material  > >& allMaterials_ );
        std::vector< std::unique_ptr< Texture > >::iterator isSameTexture( const std::filesystem::path& fullPath, std::vector< std::unique_ptr< Texture   > >& allTextures_ );
    };
}
