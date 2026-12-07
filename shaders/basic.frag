#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;
in float vIsMonster;

uniform vec3 viewPos;
uniform vec3 lightPos;
uniform vec3 lightColor;
uniform vec3 fogColor;
uniform float fogDensity;
uniform int uCaughtCount; // 被抓住次数

float rand(vec2 co){
    return fract(sin(dot(co.xy, vec2(12.9898,78.233))) * 43758.5453);
}

void main() {
    // 怪物渲染成纯黑
    if (vIsMonster > 0.5) {
        FragColor = vec4(0.0, 0.0, 0.0, 1.0); 
        return;
    }

    vec3 ambient = 0.08 * lightColor; 
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    float distance = length(lightPos - FragPos);
    float attenuation = 1.0 / (1.0 + 0.1 * distance + 0.03 * distance * distance);
    vec3 diffuse = diff * lightColor * attenuation;
    
    vec3 texColor;
    if (norm.y > 0.9) { 
        texColor = vec3(0.25, 0.22, 0.15); 
        float noise = rand(TexCoords * 100.0);
        texColor *= (0.7 + 0.3 * noise);
    } else if (norm.y < -0.9) { 
        texColor = vec3(0.55, 0.55, 0.5); 
    } else { 
        texColor = vec3(0.75, 0.65, 0.40); 
        float stain = rand(floor(TexCoords * 4.0)); 
        if (stain > 0.8) texColor *= 0.6; 
        if (fract(TexCoords.x * 15.0) < 0.1) texColor *= 0.85; 
    }

    vec3 result = (ambient + diffuse) * texColor;
    float distToCam = length(viewPos - FragPos);
    float fogFactor = 1.0 - exp(-fogDensity * distToCam);
    result = mix(result, fogColor, clamp(fogFactor, 0.0, 1.0));
    
    vec2 uv = gl_FragCoord.xy / vec2(1280.0, 720.0);
    float vignette = 16.0 * uv.x * uv.y * (1.0 - uv.x) * (1.0 - uv.y);
    result *= pow(vignette, 0.1);

    // 【红屏特效】当 uCaughtCount > 0 时触发
    if (uCaughtCount > 0) {
        vec3 bloodColor = vec3(0.8, 0.0, 0.0); // 鲜红色
        result = mix(result, bloodColor, 0.85); // 85% 强制偏红
        result *= pow(vignette, 0.3); // 视野压扁变暗
    }

    FragColor = vec4(result, 1.0);
}