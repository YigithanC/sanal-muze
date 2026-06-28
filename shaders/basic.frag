#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

#define NUM_LIGHTS 4
uniform vec3 lightPos[NUM_LIGHTS];
uniform vec3 lightColor[NUM_LIGHTS];
uniform vec3 objectColor;
uniform vec3 viewPos;
uniform bool      useTexture;
uniform sampler2D tex;

#define NUM_SPOTS 8
uniform vec3  spotPos[NUM_SPOTS];
uniform vec3  spotDir[NUM_SPOTS];
uniform float spotCutoff;  // iç koni kosinus
uniform float spotOuter;   // dış koni kosinus

// El feneri
uniform bool  flashOn;
uniform vec3  flashPos;
uniform vec3  flashDir;

void main() {
    vec3 base = useTexture ? texture(tex, TexCoord).rgb : objectColor;

    vec3 norm   = normalize(Normal);
    vec3 result = vec3(0.0);

    // ── Oda nokta ışıkları ─────────────────────────────────────────────────────
    for (int i = 0; i < NUM_LIGHTS; i++) {
        vec3 ambient  = 0.22 * lightColor[i];

        vec3 lightDir = normalize(lightPos[i] - FragPos);
        float diff    = max(dot(norm, lightDir), 0.0);
        vec3 diffuse  = diff * lightColor[i];

        vec3 viewDir    = normalize(viewPos - FragPos);
        vec3 halfwayDir = normalize(lightDir + viewDir);
        float spec      = pow(max(dot(norm, halfwayDir), 0.0), 48.0);
        vec3 specular   = 0.12 * spec * lightColor[i];

        float dist  = length(lightPos[i] - FragPos);
        float atten = 1.0 / (1.0 + 0.07 * dist + 0.017 * dist * dist);

        result += (ambient + diffuse + specular) * atten;
    }

    // ── Tablo spotları ─────────────────────────────────────────────────────────
    float coneEps = spotCutoff - spotOuter;
    for (int s = 0; s < NUM_SPOTS; s++) {
        vec3  toFrag    = normalize(FragPos - spotPos[s]);
        float theta     = dot(toFrag, normalize(spotDir[s]));
        float intensity = clamp((theta - spotOuter) / coneEps, 0.0, 1.0);

        float dist  = length(spotPos[s] - FragPos);
        float atten = 1.0 / (1.0 + 0.18 * dist + 0.06 * dist * dist);

        vec3  lDir = normalize(spotPos[s] - FragPos);
        float diff = max(dot(norm, lDir), 0.0);

        vec3  vDir = normalize(viewPos - FragPos);
        vec3  h    = normalize(lDir + vDir);
        float spec = pow(max(dot(norm, h), 0.0), 80.0);

        result += (diff + 0.30 * spec) * intensity * atten * vec3(1.0, 0.96, 0.86);
    }

    // ── El feneri ──────────────────────────────────────────────────────────────
    if(flashOn){
        vec3  toFrag    = normalize(FragPos - flashPos);
        float theta     = dot(toFrag, normalize(flashDir));
        float intensity = clamp((theta - 0.9272) / (0.9744 - 0.9272), 0.0, 1.0);

        float dist  = length(flashPos - FragPos);
        float atten = 1.0 / (1.0 + 0.05 * dist + 0.015 * dist * dist);

        vec3  lDir = normalize(flashPos - FragPos);
        float diff = max(dot(norm, lDir), 0.0);

        vec3  h    = normalize(lDir + normalize(viewPos - FragPos));
        float spec = pow(max(dot(norm, h), 0.0), 96.0);

        result += (diff + 0.5 * spec) * intensity * atten * vec3(0.94, 0.97, 1.0) * 3.0;
    }

    FragColor = vec4(result * base, 1.0);
}
