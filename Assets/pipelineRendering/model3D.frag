#version 430 core

in vec3 FragPos;    // posición del fragmento en el mundo
in vec3 Normal;     // normal interpolada
in vec2 TexCoords;  // coordenadas de textura

out vec4 FragColor; // color final del fragmento

// Luz
uniform vec3 lightPos;
uniform vec3 viewPos;
uniform vec3 lightColor;

// Material
uniform vec3 materialDiffuse;
uniform vec3 materialSpecular;
uniform vec3 materialAmbient;
uniform float materialShininess;

// Textura opcional
uniform sampler2D texture_diffuse;
uniform int hasTexture;

void main()
{
    // --- Textura ---
    vec3 baseColor = materialDiffuse;  // color por defecto
    if (hasTexture == 1) {
        baseColor *= texture(texture_diffuse, TexCoords).rgb;
    }

    // --- Iluminación simplificada ---
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);

    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), materialShininess);

    vec3 ambient = materialAmbient * lightColor;
    vec3 diffuse = diff * materialDiffuse * lightColor;
    vec3 specular = spec * materialSpecular * lightColor;

    vec3 result = ambient + diffuse + specular;
    result *= baseColor; // multiplicamos por la textura/baseColor

    FragColor = vec4(result, 1.0);
}
