<div align="center">

<img src="assets/icons/frontermind-icon_negative@256x256.svg" alt="FronterMind Logo" width="110" height="110" />

# FronterMind Harness

**El Entorno de Ejecución (Harness) Nativo, Ultrarrápido y Modular para Agentes de IA**

[![C++23](https://img.shields.io/badge/Standard-C%2B%2B23-00599C?style=for-the-badge&logo=c%2B%2B)](https://en.cppreference.com/w/cpp/23)
[![Qt 6](https://img.shields.io/badge/GUI-Qt6%20%2F%20QML-41CD52?style=for-the-badge&logo=qt)](https://www.qt.io/)
[![MCP Ready](https://img.shields.io/badge/Protocol-MCP%20JSON--RPC%202.0-cba6f7?style=for-the-badge)](https://modelcontextprotocol.io/)
[![Platform](https://img.shields.io/badge/Platform-Linux%20%7C%20Windows-89b4fa?style=for-the-badge)](#compilaci%C3%B3n-y-ejecuci%C3%B3n)
[![License](https://img.shields.io/badge/License-MIT-a6e3a1?style=for-the-badge)](LICENSE)

*Cero Electron. Cero telemetría en la nube. Latencia cero en C++23 nativo.*

[Características](#-características-principales) •
[Herramientas & MCP](#-herramientas-nativas-y-ecosistema-mcp) •
[Arquitectura](#-arquitectura-del-sistema) •
[Levantar en Windows y Linux](#-compilación-y-ejecución)

</div>

---

## ¿Por qué FronterMind Harness?

La mayoría de las interfaces actuales para modelos de lenguaje son simples clientes de chat construidos sobre Electron o wrappers web pesados que consumen más de **1.5 GB de RAM** antes siquiera de cargar un modelo, sin ofrecer un motor agéntico real sobre tu sistema y proyectos.

**FronterMind Harness** nace con una filosofía de ingeniería directa:

1. **Rendimiento Bare-Metal:** Escrito en **C++23** con renderizado acelerado por hardware en **Qt6 / QML**. Arranca en milisegundos y mantiene un consumo de memoria contenido para dejar el máximo de RAM y VRAM disponible al modelo.

2. **Capacidad Agéntica (ReAct):** Transforma modelos compatibles con *Tool Calling* (locales o BYOK) en un asistente capaz de explorar directorios, leer y editar archivos, ejecutar comandos en terminal y consultar información en tiempo real.

3. **Trazabilidad de Acciones:** Cada herramienta ejecutada por el agente deja registro claro dentro del flujo de trabajo sobre qué archivo, ruta o comando se operó.

4. **Arquitectura Desacoplada:** Un núcleo común en C++ (`src/core`) que alimenta los clientes de **Escritorio (Qt6/QML)**, **Terminal (TUI/CLI)** y **Servidor Web Local** sin duplicar la lógica principal.

---

## Características Principales

### Orquestador Agéntico ReAct y Contexto

- **Ciclo Autónomo Multi-Paso:** El motor (`AgentEngine`) gestiona llamadas a herramientas locales o MCP, reinyecta resultados en la conversación y continúa el ciclo hasta completar la tarea.
- **Control de Ventana de Contexto:** Ajuste de presupuesto de contexto (`4K` hasta `1M` tokens) con poda automática de turnos antiguos preservando el *System Prompt* y el historial de herramientas.
- **Limpieza de Razonamiento (`<think>` stripping):** Filtra bloques de pensamiento interno de turnos anteriores para ahorrar contexto en sesiones largas.

### Inferencia Local, Model Hub y Proveedores (BYOK)

- **Gestión de Motor (`EngineManager`):** Inicia, supervisa y detiene instancias locales de `llama-server` (`llama.cpp`) con soporte para plantillas `--jinja`, descarga por GPU (`-ngl`) y parada limpia del proceso.
- **Model Hub Integrado:** Exploración de repositorios GGUF en Hugging Face, ordenación por bits/cuantización, inspección de ficha técnica por bloques y gestión de modelos instalados o externos.
- **Consola en Tiempo Real:** Salida en vivo de `stdout` y `stderr` del servidor de inferencia con botón rápido para copiar registros.

### Telemetría de Hardware y Personalización

- **Monitoreo del Sistema:** Lectura de uso de **CPU**, **RAM**, **memoria del proceso** y **VRAM** (con detección de GPU dedicada en Linux vía DRM/sysfs y en Windows vía DXGI).
- **Temas e Idioma:** Cambio de paletas y tipografías en tiempo real, junto con soporte multiidioma (`ES` / `EN` / `System`).

---

## Herramientas Nativas y Ecosistema MCP

FronterMind incluye **7 herramientas nativas en C++** y soporte para servidores **MCP (Model Context Protocol)** vía `stdio`:

| Herramienta | Tipo | Descripción |
| :--- | :---: | :--- |
| `list_directory` | `Nativa C++` | Lista archivos y subdirectorios de una ruta indicando sus tamaños. |
| `read_file` | `Nativa C++` | Lee archivos de texto o código fuente con numeración de líneas y rangos (`start_line` / `end_line`). |
| `write_file` | `Nativa C++` | Crea o sobrescribe archivos generando los directorios padre necesarios. |
| `edit_file` | `Nativa C++` | Reemplaza bloques exactos (`search_text` -> `replace_text`) dentro de un archivo. |
| `run_shell_command` | `Nativa C++` | Ejecuta comandos del sistema con captura de salida estándar, errores y código de salida. |
| `web_search` | `Nativa C++` | Busca información actualizada en la web devolviendo títulos, enlaces y resúmenes. |
| `http_fetch` | `Nativa C++` | Descarga recursos HTTP/JSON y extrae texto legible. |
| **Cliente MCP** | `JSON-RPC 2.0` | Conecta servidores MCP externos (`npx`, `uvx`, ejecutables locales) y registra sus herramientas automáticamente. |

---

## Arquitectura del Sistema

```text
FronterMind-Harness/
├── assets/                   # Iconos, recursos gráficos y archivos de empaquetado
├── docs/                     # Documentación técnica y guías de uso
├── installer/                # Scripts de instalador (ej. Inno Setup en Windows)
├── scripts/                  # Scripts auxiliares y recetas de just
├── web/                      # Frontend servido en localhost por src/server
└── src/
    ├── platform/             # Detección de hardware y utilidades por plataforma
    ├── core/                 # Lógica central en C++23 (agent, context, llm, tools, mcp, hub)
    ├── libs/
    │   └── MarkdownViewer/   # Visor y resaltado de sintaxis Markdown
    ├── ui/                   # Interfaz QtQuick / QML y ViewModels
    ├── app/                  # Ejecutable de escritorio (FronterMind)
    ├── tui/                  # Interfaz de terminal (FTXUI / CLI)
    └── server/               # Servidor HTTP local
```

## Compilación y Ejecución

### Requisitos Previos
- *Herramienta de tareas:* `just`

- *Compilador C++23:* Clang 17+ o GCC 13+ en Linux | Visual Studio (MSVC / Clang-cl) en Windows

- *Construcción:* CMake 3.28+ y Ninja

- *Escritorio (Qt6):* Qt 6.5+ (Core, Network, Quick, Qml, QmlPrivate, QuickControls2, QuickDialogs2, Svg, Widgets)

- *Markdown:* libcmark-gfm (instalado en el sistema en Linux o resuelto vía vcpkg en Windows)

- Opcional para instalador `.exe` en Windows: Inno Setup (6 o 7)

## Levantar en Windows

Desde la raíz del repositorio en PowerShell:

```powershell
# Clonar el repositorio
git clone [https://github.com/tu-usuario/FronterMind-Harness.git](https://github.com/tu-usuario/FronterMind-Harness.git)
cd FronterMind-Harness

# Limpiar compilaciones anteriores (opcional) y levantar la app de escritorio
just clean
just desktop
```

Otras variantes disponibles con `just` en Windows:

```powershell
# Interfaz en terminal (TUI)
just tui

# Servidor local
just server

# Empaquetar release (.zip y/o instalador .exe)
just release
```

## Levantar en Linux

Desde la raíz del repositorio en tu terminal:

```bash
# Clonar el repositorio
git clone [https://github.com/tu-usuario/FronterMind-Harness.git](https://github.com/tu-usuario/FronterMind-Harness.git)
cd FronterMind-Harness

# Limpiar compilaciones anteriores (opcional) y levantar la app de escritorio
just clean
just desktop
```

Otras variantes disponibles con `just` en Linux:

```bash
# Interfaz en terminal (TUI)
just tui

# Servidor local
just server
```

## Documentación y Licencia
Revisa la carpeta docs/ para guías de uso y detalles técnicos del proyecto.

Distribuido bajo la licencia MIT. Consulta el archivo LICENSE para más detalles.
'@ | Set-Content -Encoding UTF8 "README.md"
