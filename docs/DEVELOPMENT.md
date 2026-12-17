# Guía de Desarrollo y Compilación

## Requisitos
* Compilador C++20/23 (GCC, Clang o MSVC)
* CMake 3.25+ y Ninja
* `vcpkg` configurado (las dependencias se gestionan desde `vcpkg.json`)
* Qt 6.x (solo si se compila `FRONTERMIND_BUILD_DESKTOP=ON`)

## Compilación Rápida

```bash
# Configurar y compilar todos los targets
cmake --preset default
cmake --build --preset default

# Compilar únicamente la TUI (sin requerir Qt6)
cmake -B build-tui -DFRONTERMIND_BUILD_DESKTOP=OFF -DFRONTERMIND_BUILD_TUI=ON
cmake --build build-tui
