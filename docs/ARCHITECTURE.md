# Arquitectura de FronterMind Harness

FronterMind Harness es un **monorepo modular en C++20 y TypeScript** diseñado bajo el principio de núcleo compartido: toda la lógica de inferencia, herramientas agénticas, protocolo MCP y persistencia reside en `src/core`, consumida por tres clientes independientes (**Desktop**, **TUI** y **Web/Server**).

---

## 1. Estructura Real del Repositorio

| Ruta | Tipo | Tecnología | Responsabilidad |
| :--- | :--- | :--- | :--- |
| `src/core/` | Librería estática | C++20 | Motor agéntico (`AgentEngine`), proveedores de modelos, streaming SSE, herramientas nativas y cliente MCP (JSON-RPC stdio). |
| `src/platform/` | Librería estática | C++20 | Abstracciones dependientes del sistema operativo (rutas de configuración, procesos, telemetría de CPU/RAM/VRAM). |
| `src/libs/MarkdownViewer/` | Librería / Módulo QML | C++20 / Qt6 / cmark | Parser Markdown y renderizador enriquecido para Desktop (soporte de bloques de código y matemáticas LaTeX). |
| `src/app/` | Ejecutable (`FronterMind`) | C++20 / Qt6 | Punto de entrada de la aplicación Desktop y ensamblaje MVVM (`main.cpp`). |
| `src/ui/` | Recursos QML + ViewModels | Qt6 / QML | Vistas, componentes (`Sidebar`, `ChatInput`, `StatusBar`), `ThemeManager` e `IconImageProvider` (Qlementine). |
| `src/tui/` | Ejecutable (`frontermind`) | C++20 / FTXUI | Cliente de terminal interactivo y modo CLI para *pipes* Unix. |
| `src/server/` | Ejecutable (`frontermind-server`) | C++20 | Servidor HTTP/SSE local y LAN (puerto por defecto `8080`), autenticación por PIN y API REST para el frontend web. |
| `web/` | SPA Frontend | Vite 6, React 19, TS, Tailwind v4 | Interfaz web modular y responsive servida por `frontermind-server` o en desarrollo vía `pnpm`. |
| `assets/` | Recursos | SVG / PNG / ICO | Identidad visual de FronterMind (logos positivo/negativo) y archivo `.desktop`. |
| `scripts/just/` | Orquestación | `just` | Recetas de compilación, limpieza y sincronización divididas en `linux.just`, `windows.just` y `web.just`. |

---

## 2. Arquitectura Interna del Frontend Web (`web/src/`)

El cliente web replica la separación por responsabilidades del código C++:

- `web/src/api/` — Cliente HTTP tipado (`client.ts`) para comunicación con `frontermind-server` (`/api/health`, `/api/models`, `/api/chat`, `/api/fs/*`).
- `web/src/types/` — Contratos de datos (`ChatMessage`, `Attachment`, `InferenceParams`, `ThemePalette`).
- `web/src/themes/` — Paletas predefinidas (`presets.ts`) y persistencia de temas personalizados en `localStorage`.
- `web/src/components/ui/` — Primitivas reutilizables (`FmIcon.tsx` conectado a los SVGs locales de Qlementine en `web/public/icons/{12,16,24,32}/`).
- `web/src/components/layout/` — `Sidebar.tsx`, `Header.tsx` e `InspectorPanel.tsx` (todos con soporte responsive y *drawers* móviles).
- `web/src/components/chat/` — `ChatComposer.tsx` (entrada de texto + adjuntos) y `MessageList.tsx`.
- `web/src/components/views/` — Vistas completas: `ModelsView.tsx` y `AppearanceView.tsx`.

---

## 3. Flujo de Datos e Inferencia

1. **Entrada:** El cliente (Desktop vía ViewModels, TUI vía FTXUI o Web vía HTTP/SSE) envía el prompt, los parámetros de muestreo (`temperature`, `top_p`, `ctx_size`, `max_tokens`) y el contexto adjunto.
2. **Orquestación (`src/core`):** `AgentEngine` ensambla el historial, inyecta las herramientas registradas (filesystem, shell, búsqueda web, servidores MCP externos) y delega la petición al backend activo (`llama-server`, Ollama o API compatible).
3. **Streaming sin bloqueo:** Los tokens se reciben en tiempo real mediante callbacks asíncronos (Qt Signals en Desktop, cola de eventos en TUI, `Transfer-Encoding: chunked` / SSE en `frontermind-server`).

---

## 4. Contrato de API del Servidor (`frontermind-server`)

Todas las rutas protegidas aceptan la cabecera opcional `X-FM-PIN` cuando el servidor se expone en red local (`--lan`).

| Método | Endpoint | Descripción |
| :--- | :--- | :--- |
| `GET` | `/api/health` | Estado del servidor y nombre del motor activo. |
| `GET` | `/api/models` | Lista de modelos persistidos y el `activeModelId`. |
| `POST` | `/api/models` | Registra un nuevo modelo (`name`, `path`, `provider`) y lo guarda en disco. |
| `POST` | `/api/models/select` | Cambia el modelo activo en caliente. |
| `DELETE` | `/api/models?id=...` | Elimina un modelo de la biblioteca persistente. |
| `POST` | `/api/chat` | Inicia una sesión de inferencia en streaming. |
| `GET` | `/api/fs/list?path=...` | *(Planificado)* Lista directorios y archivos del equipo host para el explorador de modelos GGUF y el Workspace del Agente. |
| `GET` | `/api/fs/read?path=...` | *(Planificado)* Lee el contenido de un archivo autorizado del disco host. |

---

## 5. Persistencia Compartida

Para evitar duplicar configuración entre clientes, los tres ejecutables deben leer y escribir sobre el mismo directorio de usuario gestionado por `src/platform`:

- **Linux:** `~/.config/frontermind/`
- **Windows:** `%APPDATA%\FronterMind\`

Archivos clave:
- `models.json` — Biblioteca unificada de modelos locales (`.gguf`), Ollama y endpoints remotos.
- `config.json` — Preferencias globales del motor y rutas por defecto.
- `history.db` — Base de datos SQLite con sesiones y mensajes.

---

## 6. Convenciones para Agentes Locales (Reglas del Repositorio)

1. **No crear carpetas vacías ni duplicar `src/`:** El código C++ vive exclusivamente en `src/`; el código TypeScript/React vive exclusivamente en `web/src/`.
2. **Orquestación vía `just`:** Todas las tareas de build, limpieza (`just clean`) y sincronización de iconos (`just web-icons`) se centralizan en `scripts/just/`.
3. **Iconografía única:** Desktop y Web comparten los iconos SVG de **Qlementine** (`build/_deps/qlementine-icons-src/sources/resources/icons/`) y los logos de `assets/icons/`. No mezclar librerías de iconos externas en producción.
