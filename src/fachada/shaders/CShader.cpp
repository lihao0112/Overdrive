#include "CShader.hpp"
#include <GL/gl.h>
#include <GL/glext.h>
#include <cstddef>
#include <cstdio>

#include <fstream>
#include <memory>
#include <print>
#include <string>
#include <vector>

namespace NM {

    CShader::CShader(): uiShader{ 0 }, iType_{ 0 }, bLoaded{ false } {}

    void CShader::deleteShader(){
        glDeleteShader(uiShader);
        uiShader = 0;
        bLoaded = false;
    }

    CShader::~CShader(){ 
        deleteShader(); 
    }

    bool CShader::isLoaded() const { return bLoaded; }
    
    GLuint CShader::getShaderID() const { return uiShader; }
    
    bool CShader::loadShader(const std::string& file, int type) { 
        std::ifstream fp{ file };
        if ( !fp ) {
            std::print( "No se pudo cargar el fichero del shader:{}\n", file );
            return false;
        }

        std::vector< std::string > sLines;
        std::string sLine;
        
        while ( std::getline( fp, sLine) ) sLines.push_back( sLine += "\n" );
        
        
        {
            std::vector< const char* >  sProgram;
            for ( auto& i : sLines ) {
                sProgram.push_back( i.c_str() );
            }

            uiShader = glCreateShader( type );

            glShaderSource( uiShader, sProgram.size(), sProgram.data(), NULL );
            glCompileShader( uiShader );
        }

        int isCompiled;
        glGetShaderiv(uiShader, GL_COMPILE_STATUS, &isCompiled);

        if(isCompiled == GL_FALSE) {
            int len;
            glGetShaderiv(uiShader, GL_INFO_LOG_LENGTH, &len); // necesario para saber tamaño
            std::vector<char> log(len);
            glGetShaderInfoLog(uiShader, len, &len, log.data());
            
            std::print( "Error de compilacion:\n{}\n", log.data() );
            return false;
        }

        iType_ = type;
        
        return bLoaded = true; 
    }


}