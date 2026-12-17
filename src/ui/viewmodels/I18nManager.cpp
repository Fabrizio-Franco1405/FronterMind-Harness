#include "I18nManager.h"
#include <QLocale>
#include <QSettings>

I18nManager::I18nManager(QObject *parent) : QObject(parent) {
    QSettings settings(QStringLiteral("FronterMind"), QStringLiteral("Harness"));
    m_language = settings.value(QStringLiteral("ui/language"), QStringLiteral("system")).toString();
    rebuildStrings();
}

void I18nManager::setLanguage(const QString &lang) {
    const QString normalized = (lang == "es" || lang == "en" || lang == "system") ? lang : QStringLiteral("system");
    if (m_language == normalized) return;

    m_language = normalized;
    QSettings settings(QStringLiteral("FronterMind"), QStringLiteral("Harness"));
    settings.setValue(QStringLiteral("ui/language"), m_language);

    rebuildStrings();
    emit languageChanged();
}

QString I18nManager::resolveSystemLanguage() {
    const QStringList uiLangs = QLocale::system().uiLanguages();
    if (!uiLangs.isEmpty() && uiLangs.first().startsWith(QStringLiteral("es"), Qt::CaseInsensitive)) {
        return QStringLiteral("es");
    }
    return (QLocale::system().language() == QLocale::Spanish) ? QStringLiteral("es") : QStringLiteral("en");
}

void I18nManager::rebuildStrings() {
    m_resolved = (m_language == QStringLiteral("system")) ? resolveSystemLanguage() : m_language;
    m_strings = (m_resolved == QStringLiteral("es")) ? spanishStrings() : englishStrings();
}

QVariantMap I18nManager::spanishStrings() {
    return {
        {"workspace", "ESPACIO DE TRABAJO"},
        {"navChat", "Agente & Chat"},
        {"navModels", "Motor & Modelos"},
        {"navHub", "Hub de Modelos"},
        {"navTools", "Herramientas & MCP"},
        {"navAppearance", "Apariencia & Temas"},

        {"serverLoading", "Cargando modelo..."},
        {"serverExternal", "Modo API Externa"},
        {"serverActive", "Servidor Activo"},
        {"serverStopped", "Servidor Detenido"},
        {"updateAvailable", "Actualización disponible"},
        {"updateVersionPrefix", "Versión v"},
        {"updateToastBody", "ya está disponible en GitHub."},
        {"updateViewBtn", "Ver"},

        {"languageLabel", "Idioma"},
        {"langSystem", "Sistema"},
        {"langEs", "Español"},
        {"langEn", "English"},

        {"chatHeader", "Agente Asistente"},
        {"chatModelLabel", "Modelo:"},
        {"chatWelcome", "¿En qué estamos trabajando hoy?"},
        {"chatActiveProject", "Proyecto activo: "},
        {"chatCopy", "Copiar"},
        {"chatRegenerate", "Regenerar"},

        {"settingsTitle", "Motor de Inferencia y Modelos"},
        {"settingsSubtitle", "Administra el servidor local, el presupuesto de contexto y tu biblioteca de modelos GGUF."},
        {"settingsStartEngine", "Iniciar Motor"},
        {"settingsEngineActive", "Motor Activo"},
        {"settingsFilePathPlaceholder", "Ruta al archivo .gguf"},
        {"settingsAliasPlaceholder", "Ej. Qwen3-8B-Q4_K_M"},
        {"settingsInvalidGguf", "Selecciona un archivo .gguf existente y válido."},
        {"settingsErrEmptyFields", "No has rellenado la ruta del modelo ni el nombre visible."},
        {"settingsErrMissingPath", "Aún no has ingresado la ruta del archivo .gguf."},
        {"settingsErrMissingAlias", "Debes añadir un nombre visible para el modelo."},
        {"settingsCopied", "Copiado"},
        {"settingsStopEngine", "Detener Motor"},
        {"settingsBackendTitle", "Configuración del Backend Local"},
        {"settingsEngineLabel", "Motor de Inferencia:"},
        {"settingsContextLabel", "Ventana de Contexto:"},
        {"settingsBinaryLabel", "Ruta del Binario / API:"},
        {"settingsLocalModels", "Modelos Locales GGUF"},
        {"settingsAddModel", "Añadir Modelo"},
        {"settingsNoModels", "No hay modelos registrados. Añade un archivo .gguf para comenzar."},
        {"settingsConsoleTitle", "CONSOLA DEL SERVIDOR EN TIEMPO REAL"},
        {"settingsRegisterTitle", "Registrar Modelo GGUF"},
        {"settingsFilePathLabel", "Ruta del archivo .gguf:"},
        {"settingsBrowse", "Explorar"},
        {"settingsAliasLabel", "Nombre visible:"},
        {"settingsCancel", "Cancelar"},
        {"settingsSaveModel", "Guardar Modelo"},

        {"toolsTitle", "Herramientas del Agente y Servidores MCP"},
        {"toolsSubtitle", "Estas herramientas se inyectan automáticamente en el servidor. El modelo las invoca de forma autónoma cuando lo necesita."},
        {"toolsConnectTitle", "Conectar Servidor MCP Externo"},
        {"toolsConnectBtn", "Conectar MCP"},
        {"toolsRegistered", "Herramientas Registradas"},
        {"toolsActiveSuffix", "activas"},

        {"appearanceTitle", "Apariencia y Temas"},
        {"appearanceSubtitle", "Personaliza la paleta de colores, el contraste y las fuentes tipográficas en tiempo real."},
        {"appearanceReset", "Restaurar por defecto"},
        {"appearancePresets", "Temas Predefinidos"},
        {"appearanceTypography", "Tipografía y Tamaño de Letra"},
        {"appearanceUiFont", "Fuente de la interfaz:"},
        {"appearanceMonoFont", "Fuente monoespaciada:"},
        {"appearanceBaseSize", "Tamaño base de texto:"},
        {"appearanceCustomPalette", "Paleta de colores personalizada"},

        {"hubTitle", "Hub de Modelos"},
        {"hubSubtitleExplore", "Explora repositorios GGUF en Hugging Face, compara cuantizaciones y descarga directo."},
        {"hubSubtitleInstalled", "Modelos GGUF instalados localmente"},
        {"hubTabExplore", "Explorar"},
        {"hubTabInstalled", "Instalados"},
        {"hubSearchPlaceholder", "Buscar modelos GGUF en Hugging Face (ej. gemma, qwen, llama, deepseek)..."},
        {"hubDownloading", "Descargando:"},
        {"hubCancel", "Cancelar"},
        {"hubDownloads", "descargas"},
        {"hubLikes", "me gusta"},
        {"hubViewQuants", "Ver cuantizaciones →"},
        {"hubBack", "← Volver"},
        {"hubFilesSorted", "archivos GGUF ordenados de menor a mayor bits"},
        {"hubColBits", "BITS"},
        {"hubColQuant", "QUANT"},
        {"hubColFile", "ARCHIVO (MENOR → MAYOR BITS)"},
        {"hubColSize", "PESO"},
        {"hubColVram", "VRAM EST."},
        {"hubColAction", "ACCIÓN"},
        {"hubDownload", "Descargar"},
        {"hubUninstall", "Desinstalar"},
        {"hubModelCard", "FICHA TÉCNICA DEL MODELO"},
        {"settingsSelected", "Seleccionado"},
        {"settingsSelect", "Seleccionar"},
        {"settingsCopyConsole", "Copiar consola"},
        {"settingsConsoleWaiting", "[Sistema] Esperando inicio del motor llama-server..."},
        {"chatInputPlaceholder", "Escribe un mensaje o pega código..."},
        {"toolsNativeBadge", "NATIVA C++"},
        {"toolsAliasPlaceholder", "Alias (ej. GitHub / Fetch)"},
        {"toolsCmdPlaceholder", "Comando del servidor MCP..."},
        {"colorAccent", "Color de Acento"},
        {"colorUserBubble", "Burbuja del Usuario"},
        {"colorBgBase", "Fondo Principal"},
        {"colorBgSidebar", "Fondo Barra Lateral"},
        {"colorBgSurface", "Superficies y Tarjetas"},
        {"colorBorder", "Bordes y Divisores"},
        {"colorTextPrimary", "Texto Principal"},
        {"colorTextSecondary", "Texto Secundario"},
        {"toolDesc_web_search", "Busca información actualizada en internet y devuelve una lista de títulos, URLs y resúmenes."},
        {"toolDesc_http_fetch", "Descarga el contenido de una página web o endpoint HTTP/JSON y lo devuelve como texto limpio."},
        {"toolDesc_write_file", "Crea un archivo nuevo o sobrescribe uno existente con el contenido proporcionado."},
        {"toolDesc_list_directory", "Lista los archivos y subdirectorios de una ruta dada."},
        {"toolDesc_run_shell_command", "Ejecuta un comando de terminal en el sistema operativo y devuelve la salida estándar, errores y código de salida."},
        {"toolDesc_read_file", "Lee el contenido de un archivo de texto o código fuente. Soporta lectura parcial por líneas."},
        {"toolDesc_edit_file", "Reemplaza un bloque exacto de texto por uno nuevo en un archivo."},
        {"settingsAppModels", "Instalados desde la aplicación"},
        {"settingsExternalModels", "Modelos externos"},
        {"settingsRenameAlias", "Renombrar"},
        {"settingsRenameTitle", "Cambiar alias del modelo"},
        {"settingsSave", "Guardar"},
        {"settingsModelsDirLabel", "Carpeta de instalación:"},
        {"settingsChangeDir", "Cambiar"},
        {"settingsNoAppModels", "No hay modelos instalados desde el Hub."},
        {"settingsNoExternalModels", "No hay modelos externos registrados."},
        {"hubNoInstalled", "No tienes modelos descargados todavía."}
    };
}

QVariantMap I18nManager::englishStrings() {
    return {
        {"workspace", "WORKSPACE"},
        {"navChat", "Agent & Chat"},
        {"navModels", "Engine & Models"},
        {"navHub", "Model Hub"},
        {"navTools", "Tools & MCP"},
        {"navAppearance", "Appearance & Themes"},

        {"serverLoading", "Loading model..."},
        {"serverExternal", "External API Mode"},
        {"serverActive", "Server Running"},
        {"serverStopped", "Server Stopped"},
        {"updateAvailable", "Update available"},
        {"updateVersionPrefix", "Version v"},
        {"updateToastBody", "is now available on GitHub."},
        {"updateViewBtn", "View"},

        {"languageLabel", "Language"},
        {"langSystem", "System"},
        {"langEs", "Español"},
        {"langEn", "English"},

        {"chatHeader", "Assistant Agent"},
        {"chatModelLabel", "Model:"},
        {"chatWelcome", "What are we working on today?"},
        {"chatActiveProject", "Active project: "},
        {"chatCopy", "Copy"},
        {"chatRegenerate", "Regenerate"},

        {"settingsTitle", "Inference Engine & Models"},
        {"settingsSubtitle", "Manage the local server, context budget, and your GGUF model library."},
        {"settingsStartEngine", "Start Engine"},
        {"settingsEngineActive", "Engine Running"},
        {"settingsFilePathPlaceholder", "Path to .gguf file"},
        {"settingsAliasPlaceholder", "e.g. Qwen3-8B-Q4_K_M"},
        {"settingsInvalidGguf", "Select an existing, valid .gguf file."},
        {"settingsErrEmptyFields", "Please fill in both the model path and the display name."},
        {"settingsErrMissingPath", "You have not entered the .gguf file path yet."},
        {"settingsErrMissingAlias", "You must enter a display name for the model."},
        {"settingsCopied", "Copied"},
        {"settingsStopEngine", "Stop Engine"},
        {"settingsBackendTitle", "Local Backend Configuration"},
        {"settingsEngineLabel", "Inference Engine:"},
        {"settingsContextLabel", "Context Window:"},
        {"settingsBinaryLabel", "Binary / API Path:"},
        {"settingsLocalModels", "Local GGUF Models"},
        {"settingsAddModel", "Add Model"},
        {"settingsNoModels", "No models registered. Add a .gguf file to get started."},
        {"settingsConsoleTitle", "REAL-TIME SERVER CONSOLE"},
        {"settingsRegisterTitle", "Register GGUF Model"},
        {"settingsFilePathLabel", "GGUF file path:"},
        {"settingsBrowse", "Browse"},
        {"settingsAliasLabel", "Display name:"},
        {"settingsCancel", "Cancel"},
        {"settingsSaveModel", "Save Model"},

        {"toolsTitle", "Agent Tools & MCP Servers"},
        {"toolsSubtitle", "These tools are automatically injected into the server. The model invokes them autonomously when needed."},
        {"toolsConnectTitle", "Connect External MCP Server"},
        {"toolsConnectBtn", "Connect MCP"},
        {"toolsRegistered", "Registered Tools"},
        {"toolsActiveSuffix", "active"},

        {"appearanceTitle", "Appearance & Themes"},
        {"appearanceSubtitle", "Customize color palettes, contrast, and typography in real time."},
        {"appearanceReset", "Reset to default"},
        {"appearancePresets", "Preset Themes"},
        {"appearanceTypography", "Typography & Font Size"},
        {"appearanceUiFont", "Interface font:"},
        {"appearanceMonoFont", "Monospace font:"},
        {"appearanceBaseSize", "Base text size:"},
        {"appearanceCustomPalette", "Custom color palette"},

        {"hubTitle", "Model Hub"},
        {"hubSubtitleExplore", "Browse GGUF repositories on Hugging Face, compare quantizations, and download directly."},
        {"hubSubtitleInstalled", "Locally installed GGUF models"},
        {"hubTabExplore", "Explore"},
        {"hubTabInstalled", "Installed"},
        {"hubSearchPlaceholder", "Search GGUF models on Hugging Face (e.g. gemma, qwen, llama, deepseek)..."},
        {"hubDownloading", "Downloading:"},
        {"hubCancel", "Cancel"},
        {"hubDownloads", "downloads"},
        {"hubLikes", "likes"},
        {"hubViewQuants", "View quants →"},
        {"hubBack", "← Back"},
        {"hubFilesSorted", "GGUF files sorted from low to high bits"},
        {"hubColBits", "BITS"},
        {"hubColQuant", "QUANT"},
        {"hubColFile", "FILE (LOW → HIGH BITS)"},
        {"hubColSize", "DISK SIZE"},
        {"hubColVram", "EST. VRAM"},
        {"hubColAction", "ACTION"},
        {"hubDownload", "Download"},
        {"hubUninstall", "Uninstall"},
        {"hubModelCard", "MODEL CARD OVERVIEW"},
        {"settingsSelected", "Selected"},
        {"settingsSelect", "Select"},
        {"settingsCopyConsole", "Copy console"},
        {"settingsConsoleWaiting", "[System] Waiting for llama-server engine to start..."},
        {"chatInputPlaceholder", "Write a message or paste code..."},
        {"toolsNativeBadge", "NATIVE C++"},
        {"toolsAliasPlaceholder", "Alias (e.g. GitHub / Fetch)"},
        {"toolsCmdPlaceholder", "MCP server command..."},
        {"colorAccent", "Accent Color"},
        {"colorUserBubble", "User Bubble"},
        {"colorBgBase", "Main Background"},
        {"colorBgSidebar", "Sidebar Background"},
        {"colorBgSurface", "Surfaces & Cards"},
        {"colorBorder", "Borders & Dividers"},
        {"colorTextPrimary", "Primary Text"},
        {"colorTextSecondary", "Secondary Text"},
        {"toolDesc_web_search", "Searches the web for up-to-date information and returns a list of titles, URLs, and summaries."},
        {"toolDesc_http_fetch", "Fetches the content of a web page or HTTP/JSON endpoint and returns it as clean text."},
        {"toolDesc_write_file", "Creates a new file or overwrites an existing one with the provided content."},
        {"toolDesc_list_directory", "Lists files and subdirectories inside a given path."},
        {"toolDesc_run_shell_command", "Executes a terminal command on the operating system and returns stdout, stderr, and exit code."},
        {"toolDesc_read_file", "Reads the content of a text or source code file. Supports partial line-range reading."},
        {"toolDesc_edit_file", "Replaces an exact block of text with a new one in a file."},
        {"settingsAppModels", "App-installed models"},
        {"settingsExternalModels", "External models"},
        {"settingsRenameAlias", "Rename"},
        {"settingsRenameTitle", "Rename model alias"},
        {"settingsSave", "Save"},
        {"settingsModelsDirLabel", "Installation folder:"},
        {"settingsChangeDir", "Change"},
        {"settingsNoAppModels", "No models installed from the Hub."},
        {"settingsNoExternalModels", "No external models registered."},
        {"hubNoInstalled", "You have no downloaded models yet."}
    };
}
