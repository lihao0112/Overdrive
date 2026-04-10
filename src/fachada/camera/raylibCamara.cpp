#include "raylibCamara.hpp"


namespace NM{
    void raylibCamera::initValues( Vector3D up, int projection, float fovy){
        camara_.up =  { up.x_, up.y_, up.z_};
        camara_.fovy = fovy;
        camara_.projection = projection;
    }

    void raylibCamera::begin_3D( NeverMind const& renderer ){ 
        static_cast<void>( renderer );
        BeginMode3D( camara_ ); 
    }
    void raylibCamera::end_3D(){ EndMode3D(); }
    void raylibCamera::setPosition( Vector3D position ){ camara_.position = { position.x_, position.y_, position.z_}; }
    void raylibCamera::setTarget( Vector3D target ){ camara_.target = { target.x_, target.y_, target.z_}; }
    void raylibCamera::setUp( Vector3D up ){ camara_.up = { up.x_, up.y_, up.z_}; }
    void raylibCamera::setFovy( float fovy ){ camara_.fovy = fovy; }
    
}
