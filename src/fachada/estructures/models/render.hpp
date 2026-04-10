#pragma once

namespace NM{
    struct Modelo{

        Modelo(){}

        Modelo(char const* model);

        Modelo(const Modelo&) = delete;
        Modelo& operator=(const Modelo&) = delete;

        Modelo(Modelo&& other) noexcept;

        virtual Modelo& operator=(Modelo&& other) noexcept = 0;

        virtual void LoadModelo( char const* model ) = 0;
        
        virtual void GenCubeMeshModel( float a , float e , float i ) = 0;
        virtual int getMeshCount() const = 0;
        virtual const Modelo& getModel() const  = 0;
        
        virtual ~Modelo() = 0;
        virtual void setModel(Modelo&& other) = 0;


        private:
        
        virtual void UnLoadModelo() = 0;
    };
}
