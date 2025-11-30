#pragma once

#include "geometria.h"
#include "raylib.h"
#include <algorithm> // Para std::min/max/sort
#include <cmath>
#include <cstdint>
#include <vector>

// --- Funciones de Ayuda ---

static inline float Interpolar(float val, float val_inicio, float val_fin, float v_inicio, float v_fin)
{
    if (val_fin == val_inicio)
        return v_inicio;
    float t = (val - val_inicio) / (val_fin - val_inicio);
    return v_inicio + (v_fin - v_inicio) * t;
}

// --- Optimización de Buffer de CPU  ---

static inline void LimpiarDepthBuffer(std::vector<std::vector<float>>& depthBuffer)
{
    for (auto& fila : depthBuffer) {
        std::fill(fila.begin(), fila.end(), 0.0f);
    }
}

static inline void EscribirPixelEnBuffer(
    Image& buffer_cpu,
    std::vector<std::vector<float>>& depthBuffer,
    int x, int y, float z_nuevo, Color color)
{
    // ---------------------------------------------------------
    // 1. LÓGICA DE TRANSPARENCIA (ALPHA TEST)
    // ---------------------------------------------------------
    // Si el píxel que vamos a dibujar es mayormente transparente
    // (tiene un alpha menor a 128 sobre 255), lo descartamos.
    // Esto evita que se escriba en el Z-Buffer, creando el efecto de recorte.
    if (color.a < 128) {
        return; // ¡Salimos inmediatamente! No se dibuja nada.
    }
    // ---------------------------------------------------------

    // 2. Comprobación de límites
    if (x < 0 || x >= buffer_cpu.width || y < 0 || y >= buffer_cpu.height) {
        return;
    }

    // 3. Prueba de Profundidad (Z-Buffer) normal
    if (z_nuevo > depthBuffer[y][x]) {
        depthBuffer[y][x] = z_nuevo;
        ImageDrawPixel(&buffer_cpu, x, y, color);
    }
}

// --- Muestreador de Textura ---

static inline Color MuestrearTextura(
    float u, float v,
    const Image& textura, Color* pixeles)
{
    int tex_x = (int)(u * textura.width + 0.5f);
    float v_volteado = 1.0f - v;
    int tex_y = (int)(v_volteado * textura.height + 0.5f);
    tex_x = std::max(0, std::min(tex_x, textura.width - 1));
    tex_y = std::max(0, std::min(tex_y, textura.height - 1));
    int indice = tex_y * textura.width + tex_x;
    return pixeles[indice];
}

// --- Rasterizador de Scanline Texturizado ---

// Estructura interna para mantener los valores (x, u, v) juntos
struct NodoScanline {
    float x, u, v;
};

static inline void RellenarScanlineTexturizado(
    Image& buffer_cpu,
    const std::vector<VerticePantalla>& vertices,
    float z,
    const Image& textura,
    Color* pixeles_textura,
    std::vector<std::vector<float>>& depthBuffer)
{
    if (vertices.empty())
        return;

    int minY = vertices[0].p.y, maxY = vertices[0].p.y;
    for (const auto& v : vertices) {
        minY = std::min(minY, v.p.y);
        maxY = std::max(maxY, v.p.y);
    }
    minY = std::max(0, minY);
    maxY = std::min(buffer_cpu.height - 1, maxY);

    for (int y = minY; y <= maxY; y++) {

        // --- 1. Interpolar en Aristas (Eje Y) ---
        std::vector<NodoScanline> nodos;

        for (size_t i = 0; i < vertices.size(); i++) {
            const auto& p1 = vertices[i];
            const auto& p2 = vertices[(i + 1) % vertices.size()];

            if ((p1.p.y < y && p2.p.y >= y) || (p2.p.y < y && p1.p.y >= y)) {
                if (p2.p.y == p1.p.y)
                    continue;

                float x_interpolado = Interpolar(y, p1.p.y, p2.p.y, p1.p.x, p2.p.x);
                float u_interpolado = Interpolar(y, p1.p.y, p2.p.y, p1.uv.x, p2.uv.x);
                float v_interpolado = Interpolar(y, p1.p.y, p2.p.y, p1.uv.y, p2.uv.y);

                // Guardar (x, u, v) JUNTOS
                nodos.push_back({ x_interpolado, u_interpolado, v_interpolado });
            }
        }

        if (nodos.size() < 2)
            continue;

        // Ordenamos el vector de nodos basándonos solo en 'x'
        std::sort(nodos.begin(), nodos.end(), [](const NodoScanline& a, const NodoScanline& b) {
            return a.x < b.x;
        });

        // --- 2. Interpolar en Línea (Eje X) ---
        // Ahora sí, el 'start' y 'end' están correctos.
        float x_start = nodos[0].x;
        float u_start = nodos[0].u;
        float v_start = nodos[0].v;

        float x_end = nodos[nodos.size() - 1].x;
        float u_end = nodos[nodos.size() - 1].u;
        float v_end = nodos[nodos.size() - 1].v;

        int x_start_int = std::max(0, (int)std::ceil(x_start));
        int x_end_int = std::min(buffer_cpu.width - 1, (int)std::floor(x_end));

        for (int x = x_start_int; x <= x_end_int; x++) {
            float u_pixel = Interpolar(x, x_start, x_end, u_start, u_end);
            float v_pixel = Interpolar(x, x_start, x_end, v_start, v_end);

            Color color_pixel = MuestrearTextura(u_pixel, v_pixel, textura, pixeles_textura);
            EscribirPixelEnBuffer(buffer_cpu, depthBuffer, x, y, z, color_pixel);
        }
    }
}

/**
 * @brief Dibuja una línea usando Bresenham directamente en el buffer de CPU.
 */
static inline void DibujarLineaBresenham(
    Image& buffer_cpu,
    std::vector<std::vector<float>>& depthBuffer,
    int x0, int y0, int x1, int y1, float z, Color color)
{
    int dx = std::abs(x1 - x0);
    int dy = std::abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;

    int err = (dx > dy) ? (dx >> 1) : -(dy >> 1);
    int e2;

    while (true) {
        // Usa la función optimizada que escribe en RAM
        EscribirPixelEnBuffer(buffer_cpu, depthBuffer, x0, y0, z, color);

        if (x0 == x1 && y0 == y1)
            break;

        e2 = err;
        if (e2 > -dx) {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dy) {
            err += dx;
            y0 += sy;
        }
    }
}

/**
 * @brief Dibuja el contorno de un polígono en el buffer de CPU.
 */
static inline void DibujarPoligonoContorno(
    Image& buffer_cpu,
    const std::vector<Point>& vertices,
    float z,
    std::vector<std::vector<float>>& depthBuffer)
{
    for (size_t i = 0; i < vertices.size(); i++) {
        Point p1 = vertices[i];
        Point p2 = vertices[(i + 1) % vertices.size()];

        DibujarLineaBresenham(buffer_cpu, depthBuffer, p1.x, p1.y, p2.x, p2.y, z, GREEN);
    }
}

static inline std::vector<Point> GenerarVerticesCirculo(float centroX, float centroY, float radio, int segmentos)
{
    std::vector<Point> vertices;
    for (int i = 0; i < segmentos; i++) {
        float angulo = (float)i / (float)segmentos * 2.0f * PI;
        Point p;
        p.x = (int)(centroX + cos(angulo) * radio);
        p.y = (int)(centroY + sin(angulo) * radio);
        vertices.push_back(p);
    }
    return vertices;
}
