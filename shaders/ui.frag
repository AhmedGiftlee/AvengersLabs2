#version 430 core
// [UI] 2D overlay: solid boxes + font glyphs.
in vec2 vUV;
in vec4 vColor;
out vec4 FragColor;

uniform sampler2D uFont;
uniform int uUseTexture; // 1 = sample font atlas, 0 = solid color

void main()
{
    if (uUseTexture == 1) {
        float a = texture(uFont, vUV).r;
        FragColor = vec4(vColor.rgb, vColor.a * a);
    } else {
        FragColor = vColor;
    }
}
