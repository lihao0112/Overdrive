#include <algorithm>
#include <cmath>
#include <filesystem>

#include "resource.hpp"

#include "Resource_Type/Mesh/MehsResource.hpp"
#include "Resource_Type/Material/MaterialResource.hpp"
#include "Resource_Type/Texture/TextureResource.hpp"
#include "Vertex/vertex.hpp"

#include <assimp/Importer.hpp>
#include <assimp/material.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <assimp/types.h>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <stb/stb_image.h>
#include <print>


// std::vector<std::shared_ptr<NM::Texture>> NM::resource::allTextures_;
// std::vector<std::shared_ptr<NM::Material>> NM::resource::allMaterials_;

namespace NM {
    resource::resource ( 
            const std::string& filePath, 
            std::vector< std::unique_ptr< Mesh  > >& allMeshes_,
            std::vector< std::unique_ptr< Material  > >& allMaterials_, 
            std::vector< std::unique_ptr< Texture   > >& allTextures_ ) : resourcePath{ filePath } {

                loadFile( filePath, allMeshes_, allMaterials_, allTextures_ );
    }

    void resource::loadFile ( 
            const std::string& filePath, 
            std::vector< std::unique_ptr< Mesh  > >& allMeshes_,
            std::vector< std::unique_ptr< Material  > >& allMaterials_, 
            std::vector< std::unique_ptr< Texture   > >& allTextures_  ) {
        
        Assimp::Importer importer;
        const aiScene* scene {  importer.ReadFile(
                            filePath,
                            aiProcess_CalcTangentSpace          |
                            aiProcess_Triangulate                       |
                            aiProcess_JoinIdenticalVertices             |
                            aiProcess_SortByPType

        )};

        if ( !scene ) return;

        for ( int i { 0 }; i < scene->mNumMeshes && scene->HasMeshes(); i++ ) {
            auto& Mesha { scene->mMeshes[i] };

            std::vector< vertex > Vertices;
            std::vector< unsigned int > Indexes;

            for ( int j { 0 }; j < Mesha->mNumVertices; j++ ) {
                Vector3D normal       =   Mesha->HasNormals() ? 
                                         Vector3D { Mesha->mNormals[ j ].x, Mesha->mNormals[ j ].y, Mesha->mNormals[ j ].z } : 
                                         Vector3D { 0, 0, 0 };

                Vector3D position     =   Vector3D { Mesha->mVertices[ j ].x, Mesha->mVertices[ j ].y, Mesha->mVertices[ j ].z };
                
                // vertex.texture_Coords
                Vector2D texture_Coords = Vector2D{ 0, 0 };
                if ( Mesha->HasTextureCoords( 0 ) ) {
                    texture_Coords = Vector2D { Mesha->mTextureCoords[ 0 ] [ j ].x, Mesha->mTextureCoords[ 0 ] [ j ].y };
                }
                                          
                Vertices.push_back( vertex{  normal  , position , texture_Coords  } );
            }

            for ( int j { 0 }; j < Mesha->mNumFaces; j++ ) {
                aiFace& face = Mesha->mFaces[ j ];
                for ( int k { 0 }; k < face.mNumIndices; k++ ){
                    Indexes.push_back( face.mIndices[ k ] );
                }
            }
            
            allMeshes_.push_back( std::make_unique< Mesh >( Vertices, Indexes ) );
            meshes_.push_back( allMeshes_.back().get() );
            meshMaterialIndices_.push_back( Mesha->mMaterialIndex );

        }

        for ( int i { 0 }; i < scene->mNumMaterials && scene->HasMaterials(); i++ ) {
            auto& material { scene->mMaterials[ i ]};

            aiString name;
            aiColor3D difuse_;
            
            material->Get( AI_MATKEY_COLOR_DIFFUSE, difuse_);
            Vector3D difuse{ difuse_.r, difuse_.g, difuse_.b};
            
            aiColor3D specular_;
            material->Get( AI_MATKEY_COLOR_SPECULAR, specular_);
            Vector3D specular{ specular_.r, specular_.b, specular_.b  };

            aiColor3D ambiental_;
            material->Get( AI_MATKEY_COLOR_AMBIENT, ambiental_);
            Vector3D ambiental{ ambiental_.r, ambiental_.g, ambiental_.b };

            float shininess;
            material->Get( AI_MATKEY_SHININESS, shininess);

            unsigned int textureIndex { 0 };
            aiString TexturePath;

            std::unique_ptr< Texture > newTexture { nullptr };
            
            auto itTexture = allTextures_.end();
            

            if ( AI_SUCCESS ==
                 material->GetTexture( aiTextureType_DIFFUSE, 
                                      textureIndex, 
                                      &TexturePath) ) 
            {
                const std::filesystem::path folder = std::filesystem::path(filePath).parent_path();
                const std::filesystem::path fullPath = (folder / TexturePath.C_Str()).lexically_normal();
                
                itTexture = isSameTexture( fullPath, allTextures_ );
                if (itTexture != allTextures_.end()) {
                    newTexture.swap( *itTexture );
                } else {
                    newTexture = std::make_unique< Texture >( fullPath.string() );
                }
            } 

            std::unique_ptr< Material > newMaterial { std::make_unique< Material > (difuse, 
                                                                                    specular, 
                                                                                    ambiental, 
                                                                                    shininess,
                                                                                    newTexture.get() )};
            
            auto itMaterial = isSameMaterial( newMaterial, allMaterials_);
            if (itMaterial != allMaterials_.end()) {
                materials_.push_back( itMaterial->get() );
            } else {
                allMaterials_.push_back( std::move( newMaterial ) );
                materials_.push_back( allMaterials_.back().get() );
            }
            if ( newTexture && itTexture == allTextures_.end() ) {
                allTextures_.push_back( std::move( newTexture ) );
            }
            if ( newTexture ) {
                textures_.push_back( newTexture.get() );
            }
            
            
        }

        //______________________________________________________________
        GLuint tex;
        glCreateTextures(GL_TEXTURE_2D, 1, &tex); // Crea 1 textura 2D directamente
        glTextureStorage2D(tex, 1, GL_RGBA8, 512, 512); // Asigna almacenamiento

        //______________________________________________________________

    }

    const std::vector< Mesh*  >& resource::getMeshes() const { return meshes_; }
    const std::vector< Material* >& resource::getMaterials() const { return materials_; }
    const std::vector< Texture*  >& resource::getTextures() const { return textures_; }
    const std::vector< unsigned int >& resource::getMeshMaterialIndices() const { return meshMaterialIndices_; }

    std::vector< std::unique_ptr< Material > >::iterator resource::isSameMaterial( const std::unique_ptr< Material >& newMaterial, std::vector< std::unique_ptr< Material  > >& allMaterials_ ) {
        auto itMaterial = std::find_if(  allMaterials_.begin(), 
                                    allMaterials_.end(),
                                    [ &newMaterial ]( const std::unique_ptr< Material >& mat ){
                                    if (!mat) return false;

                                    bool sameDiffuse   = mat->getDiffuse() == newMaterial->getDiffuse();
                                    bool sameSpecular  = mat->getSpecular() == newMaterial->getSpecular();
                                    bool sameAmbient   = mat->getAmbient() == newMaterial->getAmbient();
                                    bool sameShininess = std::abs(mat->getShininess() - newMaterial->getShininess()) < 0.0001f;
                                    bool sameTexture   = mat->getTexture() == newMaterial->getTexture();

                                    return sameDiffuse && sameSpecular && sameAmbient && sameShininess && sameTexture;
                                    });

        return itMaterial;
        
    }

    std::vector< std::unique_ptr< Texture > >::iterator resource::isSameTexture( const std::filesystem::path& fullPath, std::vector< std::unique_ptr< Texture   > >& allTextures_ ){
        auto itTexture = std::find_if(   allTextures_.begin(), 
                                            allTextures_.end(), 
                                            [ &fullPath ] ( const std::unique_ptr< Texture >& t){
                                                if (!t) return false;
                                            
                                                return std::filesystem::path(t->getFullTexturePath()).lexically_normal() == fullPath.lexically_normal();
                } );

        return itTexture;
    }
}
