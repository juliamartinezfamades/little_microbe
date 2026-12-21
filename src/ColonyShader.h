// Shader that draws colonies as soft, organic blobs (metaballs).
#pragma once

#include <string>

const std::string colonyVertexShader = R"(
#version 120
varying vec2 pos;

void main() {
    pos = gl_Vertex.xy;
    gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;
}
)";

const std::string colonyFragmentShader = R"(
#version 120
uniform vec3 balls[12];
uniform int total;
uniform vec3 color;
uniform vec3 rim;
uniform float radius;
uniform float seed;
varying vec2 pos;

// Value noise, used for the irregular edge and the grain.
float random(vec2 p) {
    p = mod(floor(p + 0.5), 289.0);
    vec3 q = fract(p.xyx * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

float noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float a = mix(random(i), random(i + vec2(1.0, 0.0)), f.x);
    float b = mix(random(i + vec2(0.0, 1.0)), random(i + vec2(1.0, 1.0)), f.x);
    return mix(a, b, f.y);
}

void main() {
    // Smooth minimum of circle distances: nearby blobs melt together.
    float soft = max(radius * 0.3, 2.0);
    float d = length(pos - balls[0].xy) - balls[0].z;
    float local = balls[0].z;
    for(int i = 1; i < 12; i++) {
        if(i < total) {
            float other = length(pos - balls[i].xy) - balls[i].z;
            float h = max(soft - abs(d - other), 0.0) / soft;
            local = mix(local, balls[i].z, smoothstep(-soft, soft, d - other));
            d = min(d, other) - h * h * soft * 0.25;
        }
    }

    // Noise deforms the border (more on big colonies).
    vec2 q = pos + vec2(seed, seed * 1.7);
    float big = smoothstep(12.0, 90.0, radius);
    float rough = noise(q * 0.018) * 0.65 + noise(q * 0.05) * 0.28 + noise(q * 0.2) * 0.07 - 0.5;
    d += rough * local * 0.24 * big;

    // Shading: light rim, coloured core, translucent halo.
    float depth = clamp(-d / radius, 0.0, 1.0);
    float body = smoothstep(1.8, -1.8, d);
    float core = smoothstep(mix(0.02, 0.05, big), mix(0.55, 0.26, big), depth);
    float grain = noise(q * 0.25) * 0.5 + noise(q * 0.9) * 0.5;

    vec3 result = mix(rim, color, core);
    result *= 0.88 + 0.14 * smoothstep(0.0, 0.25, depth);
    result *= 0.95 + 0.10 * grain * (0.4 + big);

    float alpha = body * mix(0.78, 0.98, smoothstep(0.0, 0.05, depth));
    float halo = 0.30 * smoothstep(4.0 + radius * 0.07, 0.0, d);
    gl_FragColor = vec4(result, max(alpha, halo));
}
)";
