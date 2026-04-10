#version 330

in vec3 vertexPosition;

out vec3 fragPosition;

uniform mat4 matView;
uniform mat4 matProjection;

void main()
{
    fragPosition = vertexPosition;
    mat4 view = mat4(mat3(matView));
    gl_Position = matProjection * view * vec4(vertexPosition, 1.0);
}
