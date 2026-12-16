# Plan Objetivo y Roadmap de Desarrollo

## Fase 1 (Completada): v0.2.0 — Base Monorepo y Desktop Funcional
- [x] Arquitectura modular C++20 (`core`, `platform`, `libs/MarkdownViewer`, `app`, `ui`, `tui`, `server`).
- [x] Orquestación unificada con `just` (`linux.just`, `windows.just`, `web.just`) y tareas en Zed/VS Code.
- [x] Aplicación Desktop en Qt6/QML con 4 vistas (`Agente & Chat`, `Motor & Modelos`, `Herramientas & MCP`, `Apariencia & Temas`).
- [x] `MarkdownViewer` con resaltado de bloques de código y renderizado matemático ampliado (22px bloque / 17px inline).
- [x] Telemetría de hardware en vivo (CPU, RAM, VRAM) y gestión del proceso `llama-server`.
- [x] Base Web en Vite 6 + React 19 + TypeScript + Tailwind v4 con diseño responsive, iconos Qlementine y favicon oficial.

---

## Fase 2 (En curso): v0.3.0 — Web LAN Completa y Persistencia Compartida
- [ ] **Persistencia unificada de modelos (`src/core` + `src/server`):**
  - Leer y escribir `models.json` en `~/.config/frontermind/` para compartir automáticamente la biblioteca de modelos entre Desktop, TUI y Web.
- [ ] **Explorador de disco del Host (`GET /api/fs/list` y `/api/fs/read`):**
  - Componente `<HostFileBrowser/>` en Web para seleccionar archivos `.gguf` sin escribir rutas a mano.
  - Selector de *Workspace* y exploración de archivos del proyecto para el Agente desde PC o celular.
- [ ] **Personalización y Laboratorio en Web:**
  - Editor de temas personalizados (paleta HEX + guardar/eliminar temas propios en `localStorage`).
  - Renderizado completo de Markdown con **KaTeX** real y resaltado de sintaxis con botón de copiar.
  - Historial multi-sesión en el sidebar (crear, renombrar, buscar y exportar a Markdown/JSON).
  - Métricas por respuesta (`tokens/s` y tiempo al primer token).

---

## Fase 3: v0.4.0 — BYOK, Seguridad Agéntica y TUI Avanzada
- [ ] **Proveedores BYOK (Bring Your Own Key):**
  - Interfaz unificada `IModelProvider` (OpenAI-compatible + adaptador nativo Google Gemini/Gemma).
  - Descubrimiento automático de modelos (`GET /models`) al ingresar una API Key.
  - Almacenamiento cifrado de claves en el llavero del sistema operativo.
- [ ] **Harness Agéntico Avanzado:**
  - Confirmación interactiva de comandos de shell y escritura de archivos.
  - Aplicación de *diffs* y ejecución de compilación/tests desde el bucle agéntico.
  - Soporte de *Prompt Caching* en proveedores compatibles.
- [ ] **TUI de Primera Clase (`src/tui`):**
  - Modo CLI *headless* para *pipes* Unix (`stdin`/`stdout`).
  - Navegación completa por teclado y soporte de sesiones SQLite compartidas.
