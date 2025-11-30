#pragma once

#include <glm/glm.hpp>

/**
 * @brief Punto 2D simple para coordenadas de pantalla (enteros).
 */
struct Point {
    int x;
    int y;
};

/**
 * @brief Vector 2D simple para coordenadas UV (flotantes).
 */
struct Vec2f {
    float x;
    float y;
};

/**
 * @brief Define un vértice en el Espacio de Modelo.
 * Contiene su posición local (ej. -50, -50) y su coordenada de textura (ej. 0, 0).
 */
struct VerticeModelo {
    glm::vec2 pos; // Vértice del modelo
    glm::vec2 uv; // Coordenada de textura (u, v)
};

/**
 * @brief Define un vértice listo para el rasterizador.
 * Contiene su posición en pantalla (ej. 400, 300) y su UV original.
 */
struct VerticePantalla {
    Point p; // El (x, y) ya transformado
    Vec2f uv; // El (u, v) original, sin cambios
};

/**
 * @brief Define un círculo de colisión simple.
 */
struct CirculoColision {
    glm::vec2 centro; // Se actualizará con la posición de la entidad
    float radio;
};

struct RectanguloColision {
    glm::vec2 centro; // Mismo trabajo para el caso CirculoColision
    float ancho;
    float alto;
};