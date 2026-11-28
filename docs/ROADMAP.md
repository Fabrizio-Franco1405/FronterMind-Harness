# Plan Objetivo y Roadmap de Desarrollo

## Fase Actual: v0.2.0 — Núcleo de Inferencia y Persistencia
* **Motor de Inferencia (`FrontCore`):** Streaming SSE token por token, soporte multi-backend local (`llama-server`, Ollama, LM Studio) y control de parámetros (`temp`, `top-p`, `-ngl`).
* **Persistencia y Chat (`FrontUI`):** Historial en SQLite local, botón de detener generación, edición/regeneración de mensajes y soporte multimodal.
* **Seguridad Agéntica:** Confirmación de comandos y control de acceso a archivos del proyecto.

## Próxima Fase: v0.3.0 — Omnicanalidad, BYOK y Harness Avanzado
* **Proveedores BYOK (Bring Your Own Key):**
  * Interfaz unificada `IModelProvider` (estándar OpenAI + adaptador nativo Google Gemini/Gemma).
  * Descubrimiento automático de modelos (`GET /models`) al ingresar una API Key.
  * Cifrado local de claves mediante llavero del sistema operativo (sin cuentas ni login obligatorio).
* **Harness de Alto Rendimiento:**
  * Integración del protocolo **MCP (Model Context Protocol)**.
  * Bucle agéntico nativo (lectura, búsqueda rápida en disco, aplicación de *diffs* y ejecución de compilación).
  * Soporte para *Prompt Caching* en APIs compatibles.
* **Expansión Omnicanal:**
  * **FrontTUI:** Aplicación de terminal interactiva con **FTXUI** y modo CLI para *pipes*.
  * **FrontServer:** Host web local (`http://127.0.0.1:4096`) con WebSockets y frontend estático en `web/`.
