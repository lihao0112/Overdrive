#include "resource_manager.hpp"
#include "resource/resource.hpp"
#include <algorithm>
#include <cstddef>
#include <memory>

namespace NM {
    Resource_Manager& Resource_Manager::Instance(){
        static Resource_Manager resourceManager;
        return resourceManager;
    }

    resource* Resource_Manager::loadModel(const std::string& filePath) {

        if ( filePath == "" || filePath == "" ) return nullptr;

        auto it = std::find_if( allResources_.begin(), allResources_.end(),
                [ &filePath ] ( std::unique_ptr< resource >& t ) {
                    if ( !t ) return false;
                    return t->resourcePath == filePath;
                });
        
        if ( it != allResources_.end() ) return it->get();

        allResources_.push_back(std::make_unique< resource >( resource{ filePath, allMeshes_, allMaterials_, allTextures_ } ) );
        
        return allResources_.back().get();
        
        /*
        auto it = cache_.find(filePath);
        if (it != cache_.end()) {
            if (auto existing = it->second.lock()) {
                return existing;
            }
        }

        auto created = std::make_shared<resource>(filePath);
        cache_[filePath] = created;
        return created;
        */
    }

    const std::vector< std::unique_ptr< Texture   > >& Resource_Manager::getTextures() const {
        return allTextures_;
    }
    
    void Resource_Manager::push_back_textures( std::unique_ptr< Texture >&& theTexture ) {
        allTextures_.push_back( std::move( theTexture ) );
    }


}
