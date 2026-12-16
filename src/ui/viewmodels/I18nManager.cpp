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
    const auto lang = QLocale::system().language();
    return (lang == QLocale::Spanish) ? QStringLiteral("es") : QStringLiteral("en");
}

void I18nManager::rebuildStrings() {
    m_resolved = (m_language == QStringLiteral("system")) ? resolveSystemLanguage() : m_language;
    m_strings = (m_resolved == QStringLiteral("es")) ? spanishStrings() : englishStrings();
}

QVariantMap I18nManager::spanishStrings() {
    return {
        // Navegación
        {"workspace", "ESPACIO DE TRABAJO"},
        {"navChat", "Agente & Chat"},
        {"navModels", "Motor & Modelos"},
        {"navHub", "Hub de Modelos"},
        {"navTools", "Herramientas & MCP"},
        {"navAppearance", "Apariencia & Temas"},

        // Estado del servidor y actualizaciones
        {"serverLoading", "Cargando modelo..."},
        {"serverExternal", "Modo API Externa"},
        {"serverActive", "Servidor Activo"},
        {"serverStopped", "Servidor Detenido"},
        {"updateAvailable", "Actualización disponible"},
        {"updateVersionPrefix", "Versión v"},
        {"updateToastBody", "ya está disponible en GitHub."},
        {"updateViewBtn", "Ver"},

        // Idioma
        {"languageLabel", "Idioma"},
        {"langSystem", "Sistema"},
        {"langEs", "Español"},
        {"langEn", "English"},

        // Hub de Modelos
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
        {"hubNoInstalled", "No tienes modelos descargados todavía."}
    };
}

QVariantMap I18nManager::englishStrings() {
    return {
        // Navigation
        {"workspace", "WORKSPACE"},
        {"navChat", "Agent & Chat"},
        {"navModels", "Engine & Models"},
        {"navHub", "Model Hub"},
        {"navTools", "Tools & MCP"},
        {"navAppearance", "Appearance & Themes"},

        // Server status & updates
        {"serverLoading", "Loading model..."},
        {"serverExternal", "External API Mode"},
        {"serverActive", "Server Running"},
        {"serverStopped", "Server Stopped"},
        {"updateAvailable", "Update available"},
        {"updateVersionPrefix", "Version v"},
        {"updateToastBody", "is now available on GitHub."},
        {"updateViewBtn", "View"},

        // Language
        {"languageLabel", "Language"},
        {"langSystem", "System"},
        {"langEs", "Español"},
        {"langEn", "English"},

        // Model Hub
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
        {"hubNoInstalled", "You have no downloaded models yet."}
    };
}
