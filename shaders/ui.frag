#version 430 core
in vec2 vUV;
in vec4 vColor;
out vec4 FragColor;

uniform sampler2D uFont;
uniform int uUseTexture; // 1 = sample font atlas, 0 = solid color

void main()
{
    if (uUseTexture == 1) {
        float glyphAlpha = texture(uFont, vUV).r;
        FragColor = vec4(vColor.rgb, vColor.a * glyphAlpha);
    } else {
        FragColor = vColor;
    }
}
