# Especifica la versión mínima de CMake requerida
cmake_minimum_required(VERSION 3.10)

# Define el nombre del proyecto
project(proyecto C CXX) 

# Especifica dónde buscar los archivos de cabecera de raylib
include_directories(/usr/local/include)

# Agrega el ejecutable.
add_executable(proyecto main.cpp)

# Enlaza las bibliotecas necesarias
target_link_libraries(proyecto PRIVATE raylib)

# -------------------------------------------------------------------------
# SOLUCIÓN: Copiar carpeta 'resources' al directorio de compilación
# -------------------------------------------------------------------------
add_custom_command(TARGET proyecto POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/resources
    ${CMAKE_CURRENT_BINARY_DIR}/resources
    COMMENT "Copiando carpeta resources al directorio de ejecucion..."
)