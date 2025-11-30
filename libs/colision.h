#pragma once

#include "geometria.h" // Para la struct CirculoColision

/**
 * @brief Comprueba la colisión entre dos círculos usando el método
 * de distancias al cuadrado (optimizado, sin usar sqrt).
 *
 * @param c1 Primer círculo.
 * @param c2 Segundo círculo.
 * @return true si hay colisión, false si no.
 */
static inline bool ComprobarColisionCirculos(const CirculoColision& c1, const CirculoColision& c2)
{
    // 1. Calcular la diferencia en los ejes X e Y
    float dx = c2.centro.x - c1.centro.x;
    float dy = c2.centro.y - c1.centro.y;

    // 2. Calcular la distancia al cuadrado (Evita usar sqrt)
    float distanciaCuadrada = (dx * dx) + (dy * dy);

    // 3. Calcular la suma de los radios
    float sumaRadios = c1.radio + c2.radio;

    // 4. Calcular la suma de radios al cuadrado
    float sumaRadiosCuadrada = sumaRadios * sumaRadios;

    // 5. Comparar los cuadrados
    return distanciaCuadrada < sumaRadiosCuadrada;
}

/*
* Agregado un tipo de colision AABB para verificar las colisiones con enemigos basicos
*/
static inline bool ComprobarColisionAABB(const RectanguloColision& r1, const RectanguloColision& r2)
{
    // Calcular las mitades de los anchos y altos
    float halfW1 = r1.ancho / 2.0f;
    float halfH1 = r1.alto / 2.0f;
    float halfW2 = r2.ancho / 2.0f;
    float halfH2 = r2.alto / 2.0f;

    // Distancia absoluta en X y Y entre los centros
    float distX = std::abs(r1.centro.x - r2.centro.x);
    float distY = std::abs(r1.centro.y - r2.centro.y);

    // Si la distancia en X es menor a la suma de mitades de anchos
    // Y la distancia en Y es menor a la suma de mitades de altos -> HAY COLISIÓN
    return (distX < (halfW1 + halfW2)) && (distY < (halfH1 + halfH2));
}