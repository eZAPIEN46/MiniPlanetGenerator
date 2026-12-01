#include <iostream>
#include <vector>
#include <cmath>
#include <cstdlib>
#include "perlinNoise.hpp"
#include "modelReader.hpp"

using namespace std;

namespace {

// Tabla de gradientes 3D unitarios (12 direcciones clasicas)
constexpr float GRAD3[12][3] = {
    { 1.0f,  1.0f,  0.0f}, {-1.0f,  1.0f,  0.0f}, { 1.0f, -1.0f,  0.0f}, {-1.0f, -1.0f,  0.0f},
    { 1.0f,  0.0f,  1.0f}, {-1.0f,  0.0f,  1.0f}, { 1.0f,  0.0f, -1.0f}, {-1.0f,  0.0f, -1.0f},
    { 0.0f,  1.0f,  1.0f}, { 0.0f, -1.0f,  1.0f}, { 0.0f,  1.0f, -1.0f}, { 0.0f, -1.0f, -1.0f}
};

// Hash determinista 3D a partir de coordenadas enteras de rejilla y semilla
inline int hash3D(int xi, int yi, int zi, unsigned int seed) {
    unsigned int h = static_cast<unsigned int>(xi) * 374761393u
                   + static_cast<unsigned int>(yi) * 668265263u
                   + static_cast<unsigned int>(zi) * 2147483647u
                   + seed * 1274126177u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return static_cast<int>((h ^ (h >> 16)) % 12u);
}

// Curva de suavizado quintic de Ken Perlin: 6t^5 - 15t^4 + 10t^3
inline float fade(float t) {
    return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
}

inline float lerp(float a, float b, float t) {
    return a + t * (b - a);
}

inline float cornerDot(int xi, int yi, int zi, float dx, float dy, float dz, unsigned int seed) {
    int gIdx = hash3D(xi, yi, zi, seed);
    return GRAD3[gIdx][0] * dx
         + GRAD3[gIdx][1] * dy
         + GRAD3[gIdx][2] * dz;
}

float perlin3D(float sx, float sy, float sz, unsigned int seed) {
    int x0 = static_cast<int>(std::floor(sx));
    int y0 = static_cast<int>(std::floor(sy));
    int z0 = static_cast<int>(std::floor(sz));

    // Coordenadas locales dentro de la celda en [0, 1]
    float fx = sx - static_cast<float>(x0);
    float fy = sy - static_cast<float>(y0);
    float fz = sz - static_cast<float>(z0);

    // Pesos suavizados en X, Y y Z
    float u = fade(fx);
    float v = fade(fy);
    float w = fade(fz);

    // 8 esquinas de la celda: (x0 + ox, y0 + oy, z0 + oz) con ox, oy, oz en {0, 1}
    float n000 = cornerDot(x0,     y0,     z0,     fx,        fy,        fz,        seed);
    float n100 = cornerDot(x0 + 1, y0,     z0,     fx - 1.0f, fy,        fz,        seed);
    float n010 = cornerDot(x0,     y0 + 1, z0,     fx,        fy - 1.0f, fz,        seed);
    float n110 = cornerDot(x0 + 1, y0 + 1, z0,     fx - 1.0f, fy - 1.0f, fz,        seed);

    float n001 = cornerDot(x0,     y0,     z0 + 1, fx,        fy,        fz - 1.0f, seed);
    float n101 = cornerDot(x0 + 1, y0,     z0 + 1, fx - 1.0f, fy,        fz - 1.0f, seed);
    float n011 = cornerDot(x0,     y0 + 1, z0 + 1, fx,        fy - 1.0f, fz - 1.0f, seed);
    float n111 = cornerDot(x0 + 1, y0 + 1, z0 + 1, fx - 1.0f, fy - 1.0f, fz - 1.0f, seed);

    // Interpolacion en X (4 pares)
    float nx00 = lerp(n000, n100, u);
    float nx10 = lerp(n010, n110, u);
    float nx01 = lerp(n001, n101, u);
    float nx11 = lerp(n011, n111, u);

    // Interpolacion en Y (2 pares)
    float nxy0 = lerp(nx00, nx10, v);
    float nxy1 = lerp(nx01, nx11, v);

    // Interpolacion final en Z
    return lerp(nxy0, nxy1, w);
}

} // namespace

void perlinNoise(unsigned int& seed, objData& obj, int chunks) {
    if (obj.vertices.empty() || chunks <= 0) return;

    float freq = static_cast<float>(chunks);
    float amplitude = 0.35f;

    for (size_t v = 0; v + 2 < obj.vertices.size(); v += 3) {
        float x = obj.vertices[v];
        float y = obj.vertices[v + 1];
        float z = obj.vertices[v + 2];

        float len = std::sqrt(x * x + y * y + z * z);
        if (len < 1e-6f) continue;

        float nx = x / len;
        float ny = y / len;
        float nz = z / len;

        float noiseVal = perlin3D(x * freq, y * freq, z * freq, seed);
        float disp = noiseVal * amplitude;

        obj.vertices[v]     = x + nx * disp;
        obj.vertices[v + 1] = y + ny * disp;
        obj.vertices[v + 2] = z + nz * disp;
    }
}




