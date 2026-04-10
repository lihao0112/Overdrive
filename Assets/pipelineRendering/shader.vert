#version 430 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec4 aColor;

// Usado solo en modo texto (location 2 = vec4 xyzw donde zw = uv)
layout(location = 2) in vec4 aVertex; // x,y,u,v
// Usado solo en modo textura HUD
layout(location = 3) in vec2 aUV; // u,v

out vec4 fragColor;
out vec2 TexCoords;

uniform int  uMode;       // 0 = geometría, 1 = texto, 2 = textura HUD
uniform mat4 projection;  // solo en modo texto

void main()
{
    if (uMode == 0)
    {
        gl_Position = vec4(aPos, 1.0);
        fragColor   = aColor;
        TexCoords   = vec2(0.0);
    }
    else if (uMode == 1)
    {
        gl_Position = projection * vec4(aVertex.xy, 0.0, 1.0);
        TexCoords   = aVertex.zw;
        fragColor   = vec4(1.0); // no se usa en frag modo texto
    }
    else
    {
        gl_Position = vec4(aPos, 1.0);
        TexCoords   = aUV;
        fragColor   = vec4(1.0);
    }
}
