#version 330 core
out vec4 FragColor;
in vec2 TexCoords;
uniform sampler2D screenTexture;
uniform vec3 playerPos;
void main() {
    vec4 texColor = texture(screenTexture, TexCoords);
    vec2 pUV = vec2(playerPos.x / 41.0, 1.0 - (playerPos.z / 41.0));
    float dist = length(TexCoords - pUV);
    if (dist < 0.03) {
        texColor = vec4(1.0, 0.0, 0.0, 1.0); 
    }
    FragColor = texColor;
}