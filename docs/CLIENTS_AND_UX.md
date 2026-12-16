# Matriz de Clientes y Estándares de UX

FronterMind no construye tres copias de la misma aplicación. Cada cliente comparte la identidad visual (**Catppuccin Mocha** por defecto, logo oficial e iconos **Qlementine**), pero responde a un **flujo de trabajo distinto** con capacidades exclusivas que los otros dos no replican.

---

## 1. Propósito y Virtudes Exclusivas por Cliente

### A. TUI (`src/tui` — FTXUI)
- **Referente:** OpenCode, Hermes, flujos de trabajo en Neovim / tmux.
- **Usuario objetivo:** Quien vive en la terminal y prioriza velocidad, teclado y consumo mínimo.
- **Capacidades exclusivas (que Desktop y Web nunca tendrán):**
  - Arranque instantáneo y huella de memoria mínima (~15 MB de RAM).
  - **Composición Unix y *pipes*:** `git diff | frontermind "resume estos cambios"`, redirección directa de `stdin`/`stdout`.
  - Operación nativa sobre **SSH puro** en servidores remotos sin entorno gráfico.
  - Navegación 100% por teclado con atajos rápidos.

### B. Desktop (`src/app` + `src/ui` — Qt6 / QML)
- **Referente:** Claude Code Harness, DeepSeek Harness, Open Claw.
- **Usuario objetivo:** Quien busca una estación de trabajo agéntica nativa de alto rendimiento en su propia PC.
- **Capacidades exclusivas (que TUI y Web no necesitan replicar):**
  - **Telemetría de hardware en tiempo real:** monitoreo directo de CPU, RAM y VRAM de la GPU en la barra de estado.
  - **Control nativo del proceso del motor:** iniciar, detener, reiniciar `llama-server` y leer su consola `stdout/stderr` en vivo.
  - **Integración nativa con el SO:** diálogos de sistema operativos sin restricciones de navegador, bandeja del sistema y latencia cero sobre el disco local.

### C. Web Local / LAN (`src/server` + `web/`)
- **Referente:** Consola de control remoto y laboratorio de inferencia (estilo `llama.cpp` UI evolucionado).
- **Usuario objetivo:** Quien quiere usar su PC como servidor de IA y operar el agente desde **cualquier dispositivo** (celular, tablet, otra laptop en la red local).
- **Capacidades exclusivas (que TUI y Desktop no tienen):**
  - **Acceso multi-dispositivo y responsive (`h-dvh`):** operar el chat, adjuntar documentos y explorar el disco del equipo host desde el teléfono móvil con protección por PIN LAN.
  - **Renderizado web enriquecido:** fórmulas matemáticas con **KaTeX** real, diagramas **Mermaid**, tablas interactivas y vista previa de código/HTML.
  - **Laboratorio de inferencia y multi-sesión:** historial persistente con búsqueda, exportación a Markdown/JSON, perfiles de muestreo en vivo, ventana de contexto libre (hasta 1M+ tokens) y **creador de temas personalizados** persistentes.

---

## 2. Reglas Estrictas de Lenguaje y UX (Obligatorio para Agentes)

1. **Cero jerga de desarrollador en la UI:**
   - **Prohibido** mostrar comandos internos al usuario final (ej. nunca escribir *"ejecuta `just server-lan`"* o *"compila con CMake"* dentro de la interfaz).
   - Todo texto visible debe ser **formal, neutral, claro y orientado a la acción** (ej. *"Servicio sin conexión"*, *"Escribe una consulta o adjunta un documento para comenzar"*).
2. **Controles sin límites artificiales:**
   - Los parámetros numéricos críticos (como la ventana de contexto o el límite de tokens) deben permitir **entrada libre por teclado** (ej. `1000000` para 1M), acompañados opcionalmente de botones de acceso rápido (`8K`, `32K`, `128K`, `1M`).
3. **Responsive real en Web:**
   - Usar `h-dvh` para evitar que la barra de direcciones en Android/iOS oculte el compositor de mensajes.
   - En pantallas pequeñas (`< 768px`), tanto el menú lateral izquierdo como el panel de parámetros derecho deben funcionar como *drawers* deslizables con fondo atenuado.
4. **Fidelidad visual:**
   - Usar siempre el logo oficial (`/brand/frontermind-icon_negative@256x256.svg`) en el favicon, cabecera y pantalla de bienvenida.
   - Usar `<FmIcon name="..." size={12|16|24|32} />` con las rutas reales de Qlementine.
