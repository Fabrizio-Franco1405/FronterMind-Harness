# Arquitectura de FronterMind Harness

FronterMind sigue un diseño **Monorepo Modular** donde toda la lógica reside en una librería C++ sin interfaz gráfica (`FrontCore`), consumida por tres clientes independientes.

## Módulos del Sistema

| Módulo | Ruta | Tipo | Responsabilidad |
| :--- | :--- | :--- | :--- |
| **FrontCore** | `src/core` | Librería | Enrutador `IModelProvider`, BYOK, SSE Streaming, MCP, Tool Calling y SQLite. |
| **FrontMarkdownViewer** | `src/markdown` | Librería | Motor de renderizado Markdown y resaltado de sintaxis para Qt6. |
| **FrontUI** | `src/desktop` | Ejecutable | Aplicación de escritorio en Qt6/QML con `ThemeManager`. |
| **FrontTUI** | `src/tui` | Ejecutable | Interfaz de terminal en FTXUI y comandos CLI *headless*. |
| **FrontServer** | `src/server` | Ejecutable | Servidor HTTP/WebSocket local que sirve el frontend ubicado en `web/`. |

## Flujo de Datos (Latencia 0)
1. El cliente (Desktop, TUI o Web) envía el prompt a `FrontCore`.
2. `FrontCore` gestiona el contexto, aplica las herramientas autorizadas (MCP / Filesystem) y abre la conexión con el proveedor seleccionado (Local o API BYOK).
3. Los tokens recibidos vía SSE se despachan mediante callbacks asíncronos directamente a la interfaz activa sin bloquear el hilo principal.
