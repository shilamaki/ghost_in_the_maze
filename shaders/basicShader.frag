#version 330 core

in vec3 fcolor;
in vec3 fNormal;
in vec3 fPos;
in vec3 fPosEye;
in vec2 fUV;

out vec4 FragColor;


uniform int textActive;      // 1 = Activo (usa textura), 0 = Inactivo (usa fcolor)
uniform sampler2D text;



// ─── Llum ambient ──────────────────────────────────────
uniform vec3  ambientColor;      // p.ex. (0.15,0.15,0.15)

// ─── Focus principal (sol) ────────────────────────────
uniform vec3  sunPos;            // posicio al mon
uniform vec3  sunColor;          // color seleccionable
uniform float sunOn;             // 1.0 = actiu, 0.0 = apagat

// ─── Mode nocturn ────────────────────────────────────
uniform int   nightMode;         // 0/1

// ─── Llanterna del personatge (nocturn) ──────────────
uniform vec3  torchPos;          // posicio de la llanterna (cap del jugador)
uniform vec3  torchDir;          // direccio cap on mira
uniform float torchOn;           // 1.0 si nocturn actiu

// ─── Focus del fantasma (nocturn) ────────────────────
uniform vec3  ghostLightPos;
uniform vec3  ghostLightDir;
uniform float ghostLightOn;

// ─── Spotlight de monedes ─────────────────────────────
#define MAX_COINS 10
uniform int   numCoins;
uniform vec3  coinLightPos[MAX_COINS];
uniform vec3  coinLightDir[MAX_COINS];   // normal rotada de la moneda

// ─────────────────────────────────────────────────────
// Funció genèrica difusa puntual (sense atenuació d'angle)
vec3 pointDiffuse(vec3 lPos, vec3 lColor, vec3 N, vec3 fragPos)
{
    vec3 L = normalize(lPos - fragPos);
    float diff = max(dot(N, L), 0.0);
    return diff * lColor;
}

// Spotlight: product escalar direccio-raig (attenuació angular + distancia 4u)
vec3 spotLight(vec3 lPos, vec3 lDir, vec3 lColor,
               vec3 N, vec3 fragPos)
{
    vec3  toFrag = fragPos - lPos;
    float dist   = length(toFrag);
    if (dist > 4.0) return vec3(0.0);

    vec3  L      = normalize(-toFrag);
    float cosAng = max(dot(normalize(lDir), -L), 0.0);  // clamp [0,1]
    float diff   = max(dot(N, L), 0.0);

    // Sigmoid suau basada en la distancia
    float atten  = 1.0 / (1.0 + exp(3.0 * (dist - 3.5)));

    return diff * cosAng * atten * lColor;
}

// Spotlight llanterna (con du sencer, FOV estret ~20 graus)
vec3 torchLight(vec3 lPos, vec3 lDir, vec3 lColor,
                vec3 N, vec3 fragPos)
{
    vec3  toFrag  = fragPos - lPos;
    float dist    = length(toFrag);
    if (dist > 6.0) return vec3(0.0);

    vec3  L       = normalize(-toFrag);
    float cosAng  = dot(normalize(lDir), -L);
    // Con de 25 graus (cos(25°) ≈ 0.906)
    if (cosAng < 0.906) return vec3(0.0);
    float spotFac = pow(cosAng, 16.0);
    float diff    = max(dot(N, L), 0.0);
    float atten   = 1.0 / (1.0 + 0.3 * dist * dist);
    return diff * spotFac * atten * lColor;
}

void main()
{
    vec3 N = normalize(fNormal);
    vec3 result = vec3(0.0);

    vec3 baseColor = fcolor;
    if (textActive == 1) {
        baseColor = texture(text, fUV).xyz;
    }


    // Ambient sempre actiu
    result += ambientColor * baseColor;

    // Sol (focus principal) – apagat en mode nocturn
    if (sunOn > 0.5) {
        result += pointDiffuse(sunPos, sunColor, N, fPos) * fcolor;
    }

    // Llanterna groga (mode nocturn, personatge)
    if (nightMode == 1 && torchOn > 0.5) {
        vec3 tColor = vec3(1.0, 0.85, 0.2);  // groc
        result += torchLight(torchPos, torchDir, tColor, N, fPos) * fcolor;
    }

    // Focus del fantasma (mode nocturn)
    if (nightMode == 1 && ghostLightOn > 0.5) {
        vec3 gColor = vec3(0.6, 0.0, 1.0);   // porpra fantasmal
        result += spotLight(ghostLightPos, ghostLightDir, gColor, N, fPos) * fcolor;
    }

    // Focus de cada moneda
    for (int i = 0; i < numCoins; i++) {
        vec3 cColor = vec3(1.0, 0.9, 0.0);   // daurat
        result += spotLight(coinLightPos[i], coinLightDir[i], cColor, N, fPos) * fcolor;
    }

    FragColor = vec4(result, 1.0);
}
