#version 430 core

layout(location = 0) in vec3 aPos;      // posición del vértice
layout(location = 1) in vec3 aNormal;   // normal del vértice
layout(location = 2) in vec2 aTexCoords;// coordenadas UV

out vec3 FragPos;    // posición en espacio mundo
out vec3 Normal;     // normal interpolada
out vec2 TexCoords;  // coordenadas de textura

// Matrices de transformación
uniform mat4 model;      // model matrix
uniform mat4 view;       // view matrix
uniform mat4 projection; // projection matrix

void main()
{
    // Calcula posición del fragmento en espacio mundo
    FragPos = vec3(model * vec4(aPos, 1.0));

    // Normal transformada correctamente
    Normal = mat3(transpose(inverse(model))) * aNormal;

    // Pasamos las coordenadas de textura
    TexCoords = aTexCoords;

    // Posición final en clip space
    gl_Position = projection * view * vec4(FragPos, 1.0);
}