#include "libs/colision.h"
#include "libs/entidad.h"
#include "libs/geometria.h"
#include "libs/rasterizador.h"
#include <iostream>

#include "raylib.h"

#include <string>
#include <vector>

#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>
#endif

// Constantes globales de la escena
const int SCREEN_WIDTH = 800;
const int SCREEN_HEIGHT = 600;
const float TIEMPO_DE_JUEGO = 25.0f;
const int ENEMIGOS_MAXIMOS = 100;


// Estado global del juego
enum EstadoJuego {
    PRESENTACION,
    JUGANDO,
    CREDITOS,
    TEMPORIZADOR
};

EstadoJuego estadoActual = PRESENTACION;
float tiempoConteo = 5.0f;

// --- Función de Ayuda para crear texturas ---
Image CargarTexturaOPlaceholder(const char* nombreArchivo, Color fallbackColor)
{
    Image textura = LoadImage(nombreArchivo);
    std::cout << "Imagen: " << nombreArchivo << std::endl;
    if (textura.data == NULL) {
        // Si falla, crea una textura de 64x64
        textura = GenImageColor(64, 64, fallbackColor);
        std::cout << "Archivo no encontrado" << std::endl;
    } else {
        int nuevoAncho = textura.width * 20;
        int nuevoAlto = textura.height * 20;
        ImageResize(&textura, nuevoAncho, nuevoAlto);
    }
    return textura;
}

void EscenaInicial() {
    const char* titulo = "Lluvia de Slimes";
    int anchoTitulo = MeasureText(titulo, 40);
    DrawText(titulo, (SCREEN_WIDTH - anchoTitulo) / 2, SCREEN_HEIGHT / 3, 40, WHITE);

    const char* subtitulo = "Presione ENTER para comenzar";
    int anchoSub = MeasureText(subtitulo, 20);
    if ((int)(GetTime() * 2) % 2 == 0) {
        DrawText(subtitulo, (SCREEN_WIDTH - anchoSub) / 2, SCREEN_HEIGHT / 2 + 50, 20, GREEN);
    }

}

void DefinirBarraDeTiempo(float tiempoRestante){
    const float TIEMPO_MAXIMO = TIEMPO_DE_JUEGO;
    float anchoTotalBarra = (float)SCREEN_WIDTH / 4.0f; // 1/4 de pantalla
    float altoBarra = 20.0f;
    
    // Posicion X para que este CENTRADA
    float posX = 10.0f;
    float posY = 35.0f; // Un poco separado del techo

    // Calculo del ancho actual (Regla de tres)
    // (TiempoActual / TiempoMaximo) * AnchoTotal
    // para calcular el porcentaje de barra que resta para [TIEMPO_MAXIMO]
    float anchoActual = (tiempoRestante / TIEMPO_MAXIMO) * anchoTotalBarra;

    DrawRectangleLines(posX - 2, posY - 2, anchoTotalBarra + 4, altoBarra + 4, WHITE);
    
    Color colorBarra = GREEN;
    if (tiempoRestante < 5.0f) colorBarra = RED; // Alerta en los últimos 5 seg
    else if (tiempoRestante < 10.0f) colorBarra = ORANGE;

    DrawRectangle(posX, posY, anchoActual, altoBarra, colorBarra);
    std::string textoTiempo = std::to_string((int)tiempoRestante) + "s";
    DrawText(textoTiempo.c_str(), posX + 5, posY + 2, 20, WHITE);

}

void Jugar(
    Jugador& jugador,                            
    std::vector<EnemigoBasico>& enemigos,
    std::vector<EnemigoBasico>& enemigosChocados,  
    Texture2D& lienzo,                             
    std::vector<std::vector<float>>& depthBuffer, 
    Image& buffer_cpu,
    Image& texSuelo,
    float& tiempoRestante 
) {

    if (tiempoRestante > 0) {
        tiempoRestante -= GetFrameTime();
    } else {
        tiempoRestante = 0.0f;
    }

    // Configuramos el centro de la caja del jugador
    // para apoyar la deteccion de las colisiones
    jugador.caja.centro = jugador.posicion; 
    jugador.caja.ancho = 40.0f * jugador.escala.x;
    jugador.caja.alto = 40.0f * jugador.escala.y;

    for (auto it = enemigos.begin(); it != enemigos.end(); ) {
        // 1. Actualizar lógica del enemigo (movimiento)
        it->Actualizar(SCREEN_WIDTH, SCREEN_HEIGHT);
        
        // Sincronizar caja del enemigo
        it->caja.centro = it->posicion; 

        // 2. Comprobar Colisión AABB con el Jugador
        if (ComprobarColisionAABB(jugador.caja, it->caja)) {
            
            // A. Guardar en el vector de historial (copia)
            enemigosChocados.push_back(*it); 
            
            // B. Borrar del vector activo
            // 'erase' devuelve el iterador al siguiente elemento válido
            it = enemigos.erase(it); 
            
            // (Opcional) Efecto visual o sonido aquí
            // PlaySound(fxGolpe);

        } else {
            // Si no chocó, avanzamos al siguiente enemigo
            ++it;
        }
    }

    //Actualizar Enemigos (Caída)
    for (auto& enemigo : enemigos) {
        enemigo.Actualizar(SCREEN_WIDTH, SCREEN_HEIGHT);
    }

    LimpiarDepthBuffer(depthBuffer);
    ImageClearBackground(&buffer_cpu, BLACK);



    Rectangle fuenteRec = { 0, 0, (float)texSuelo.width, (float)texSuelo.height };
    Rectangle destRec = { 0, (float)SCREEN_HEIGHT - texSuelo.height, (float)SCREEN_WIDTH, (float)texSuelo.height };
    
    ImageDraw(&buffer_cpu, texSuelo, fuenteRec, destRec, WHITE);
    jugador.Actualizar(SCREEN_WIDTH, SCREEN_HEIGHT);
    for (auto& enemigo : enemigos) {
        enemigo.Dibujar(buffer_cpu, depthBuffer);
    }

    jugador.Dibujar(buffer_cpu, depthBuffer);

    UpdateTexture(lienzo, buffer_cpu.data);
    ClearBackground(BLACK);
    DrawTexture(lienzo, 0, 0, WHITE);
    std::string textoChoques = "Slimes atrapados: " + std::to_string(enemigosChocados.size());
    DrawText(textoChoques.c_str(), 10, 70, 20, RED);
    
    DrawFPS(10, 10);
    DefinirBarraDeTiempo(tiempoRestante);
}

void Creditos(std::vector<EnemigoBasico>& enemigosChocados) {
    const char* titulo = "FIN DE JUEGO";
    int sizeTitulo = 40;
    int anchoTitulo = MeasureText(titulo, sizeTitulo);
    DrawText(titulo, (SCREEN_WIDTH - anchoTitulo) / 2, SCREEN_HEIGHT / 3, sizeTitulo, RED);

    std::string textoPuntos = "Puntos conseguidos: " + std::to_string(enemigosChocados.size());
    int sizePuntos = 30;
    int anchoPuntos = MeasureText(textoPuntos.c_str(), sizePuntos);
    DrawText(textoPuntos.c_str(), (SCREEN_WIDTH - anchoPuntos) / 2, SCREEN_HEIGHT / 2, sizePuntos, WHITE);

    const char* reinicio = "Presione ENTER para reiniciar juego / ESC para salir";
    int sizeReinicio = 20;
    int anchoReinicio = MeasureText(reinicio, sizeReinicio);

    // Efecto de parpadeo suave
    Color colorReinicio = (GetTime() * 2 - (int)(GetTime() * 2) > 0.5) ? GRAY : DARKGRAY;
    DrawText(reinicio, (SCREEN_WIDTH - anchoReinicio) / 2, (SCREEN_HEIGHT / 3) * 2, sizeReinicio, colorReinicio);
}

void InicializarEnemigos(
    std::vector<EnemigoBasico>& enemigos, 
    std::vector<EnemigoBasico>& enemigosChocados, 
    Color* texEnemigoPix, 
    Image texEnemigoImg,
    std::vector<VerticeModelo> modelo_cuadrado
) {


    for(int i = 0; i < ENEMIGOS_MAXIMOS; i++) {
        // Crear enemigo Z=2.0 (detrás del jugador que suele ser Z=3.0)
        EnemigoBasico nuevoEnemigo(modelo_cuadrado, texEnemigoImg, texEnemigoPix, 20.0f, 2.0f);
        
        // Asignar posición inicial aleatoria arriba
        nuevoEnemigo.SpawnAleatorio(SCREEN_WIDTH);
        
        // Agregar al vector
        enemigos.push_back(nuevoEnemigo);
    }

    enemigosChocados.clear();
}


void MostrarTemporizadorInicial() {
    ClearBackground(BLACK);

    std::string textoNumero = std::to_string((int)std::ceil(tiempoConteo - 1));
    
    // Si ya es 0, podemos mostrar "GO!" o el 0
    if (tiempoConteo <= 1.0f && tiempoConteo > 0.0f) textoNumero = "1";
    if (tiempoConteo - 1 <= 0.0f) textoNumero = "YA!";

    int tamanoFuente = 160;
    int anchoTexto = MeasureText(textoNumero.c_str(), tamanoFuente);
    
    DrawText(
        textoNumero.c_str(), 
        (SCREEN_WIDTH - anchoTexto) / 2, 
        (SCREEN_HEIGHT - tamanoFuente) / 2, 
        tamanoFuente, 
        WHITE
    );

    const char* subtexto = "Preparate...";
    int anchoSub = MeasureText(subtexto, 30);
    DrawText(subtexto, (SCREEN_WIDTH - anchoSub) / 2, (SCREEN_HEIGHT / 2) + 100, 30, GRAY);

    estadoActual = JUGANDO;
}

int main(void)
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "MiniProyecto 1 - Lluvia de slimes");
    SetTargetFPS(60);
    HideCursor();
    EstadoJuego estadoActual = PRESENTACION;
    float tiempoDeJuego = TIEMPO_DE_JUEGO;

    Image buffer_cpu = GenImageColor(SCREEN_WIDTH, SCREEN_HEIGHT, BLACK);
    Texture2D lienzo = LoadTextureFromImage(buffer_cpu);
    std::vector<std::vector<float>> depthBuffer(
        SCREEN_HEIGHT,
        std::vector<float>(SCREEN_WIDTH, 0.0f));
    Image texJugadorImg = CargarTexturaOPlaceholder("resources/player_new.png", BLUE);
    Image texEnemigoImg = CargarTexturaOPlaceholder("resources/enemigo.png", RED);


    Image texSueloImg = CargarTexturaOPlaceholder("resources/suelo.png", BROWN);
    ImageResize(&texSueloImg, SCREEN_WIDTH, 20);


    Color* texJugadorPix = LoadImageColors(texJugadorImg);
    Color* texEnemigoPix = LoadImageColors(texEnemigoImg);
    const std::vector<VerticeModelo> modelo_cuadrado = {
        { { -20, -20 }, { 0.0, 1.0 } },
        { { 20, -20 }, { 1.0, 1.0 } },
        { { 20, 20 }, { 1.0, 0.0 } },
        { { -20, 20 }, { 0.0, 0.0 } }
    };

    Jugador jugador(modelo_cuadrado, texJugadorImg, texJugadorPix, 20.0f, 3.0f);
    jugador.escala = { 3.5f, 3.5f };
    
    std::vector<EnemigoBasico> enemigos;
    enemigos.reserve(ENEMIGOS_MAXIMOS); // Reservar memoria para eficiencia


    // Para este caso he decidido 
    // Implementar un vector para generar un "historico"
    // de las colisiones con las instancias de enemigos
    // ayudara a contabilizar los puntos
    std::vector<EnemigoBasico> enemigosChocados;

    InicializarEnemigos(enemigos, enemigosChocados, texEnemigoPix, texEnemigoImg, modelo_cuadrado);

    while (!WindowShouldClose()) {

        if ( GetKeyPressed() ) {
            if (KEY_ENTER) {
                if (estadoActual == PRESENTACION) {
                    estadoActual = TEMPORIZADOR;
                    tiempoConteo = 6.0f;
                }

                if (estadoActual == CREDITOS) {
                    InicializarEnemigos(enemigos, enemigosChocados, texEnemigoPix, texEnemigoImg, modelo_cuadrado);
                    tiempoConteo = 6.0f;
                    tiempoDeJuego = 25.0f;
                    estadoActual = TEMPORIZADOR;
                }
            }
        }
        // Basamos el temporizador inicial
        // En el mismo conteo frames por segundos FPS
        // para mas presicion
        tiempoConteo -= GetFrameTime();

        if (tiempoConteo <= 0.0f) {
            tiempoConteo = 0.0f;
            if (estadoActual == TEMPORIZADOR)
                estadoActual = JUGANDO; 
        }
        BeginDrawing();
            switch(estadoActual){
                case PRESENTACION:
                    EscenaInicial();
                break;
                case JUGANDO:
                    Jugar(
                        jugador,
                        enemigos,
                        enemigosChocados,
                        lienzo,
                        depthBuffer,
                        buffer_cpu,
                        texSueloImg,
                        tiempoDeJuego
                    );

                    if (enemigos.size() == 0 || enemigosChocados.size() == ENEMIGOS_MAXIMOS || tiempoDeJuego <= 0) {
                        estadoActual = CREDITOS;
                    }
                break;
                case TEMPORIZADOR:
                    if (tiempoConteo > 0) {
                        MostrarTemporizadorInicial();
                    }
                    else
                        estadoActual = JUGANDO;
                break;
                default:
                    Creditos(enemigosChocados);
                break;
            }
        EndDrawing();
    }

    // --- 9. Limpieza ---
    UnloadImageColors(texJugadorPix);
    UnloadImageColors(texEnemigoPix);
    UnloadImage(texJugadorImg);
    UnloadImage(texEnemigoImg);
    UnloadImage(buffer_cpu);
    UnloadTexture(lienzo);
    CloseWindow();

    return 0;
}