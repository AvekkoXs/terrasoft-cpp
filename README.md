# Terrasoft (C++)

Implementación en C++ del sistema de gestión y compraventa de terrenos, configurada con CMake y persistencia local mediante archivos CSV.

## Estructura del proyecto

```text
.
├── datos/
│   ├── personas.csv
│   ├── terrenos.csv
│   └── transacciones.csv
├── CMakeLists.txt
├── datos.hpp
├── main.cpp
└── modelo.hpp
```

## Requisitos

- Compilador de C++ con soporte moderno (`g++` o `clang++`).
- CMake 3.10 o superior.

## Compilación y ejecución

Clona el repositorio y compila el proyecto con CMake:

```bash
git clone https://github.com/AvekkoXs/terrasoft-cpp.git
cd terrasoft-cpp
cmake -S . -B build
cmake --build build
```

Ejecuta el binario generado desde la raíz del proyecto para que encuentre la carpeta `datos/`:

```bash
./build/terrasoft    # Ajusta el nombre si CMakeLists.txt define otro ejecutable
```

## Datos

La aplicación lee y escribe la información de personas, terrenos y transacciones en los archivos CSV dentro de la carpeta `datos/`.
