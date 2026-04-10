#version 430 core

in vec4 fragColor;
in vec2 TexCoords;

out vec4 outColor;

uniform int       uMode;
uniform sampler2D text;
uniform vec4      textColor;
uniform sampler2D gSampler;

void main()
{
    if (uMode == 0)
    {
        outColor = fragColor;
    }
    else if ( uMode == 1 )
    {
        float alpha = texture(text, TexCoords).r;
        outColor = vec4(textColor.rgb, textColor.a * alpha);
    }
    else if (uMode == 2)
    {
        outColor = texture(gSampler, TexCoords);
    }
}
