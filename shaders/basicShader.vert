#version 330 core

in vec3 vertex;
in vec3 normal;
in vec3 color;
in vec2 UV; // ◄ NUEVO: Entrada de coordenadas de textura

uniform mat4 TG, PM, VM;

// Lighting outputs
out vec3 fcolor;
out vec3 fNormal;
out vec3 fPos;       // posicio al mon (world space)
out vec3 fPosEye;    // posicio en camera space
out vec2 fUV;        // ◄ NUEVO: Salida hacia el fragment shader

void main()
{
    vec4 worldPos = TG * vec4(vertex, 1.0);
    fPos    = worldPos.xyz;
    fPosEye = (VM * worldPos).xyz;
    fNormal = normalize(mat3(transpose(inverse(TG))) * normal);
    fcolor  = color;
    fUV = vertex.xz * 0.5;
    gl_Position = PM * VM * worldPos;
}