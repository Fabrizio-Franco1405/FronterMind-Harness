// ============================================================================
// ARCHIVO: src/ui/controllers/ChatUiHelper.h
// RESPONSABILIDAD ÚNICA (SRP): Formateo de trazas UI, normalización de rutas
// y cálculo de hardware (VRAM -> Capas GPU -ngl).
// ============================================================================
#pragma once

#include <QString>
#include <QStringList>
#include <QFileInfo>
#include <QUrl>
#include <QDir>
#include <QtGlobal>

namespace ChatUiHelper {

// --- 1. Normalización multiplataforma de rutas (Linux / Windows) ---
inline QString normalizeFilePath(const QString &rawPath) {
    QString p = rawPath.trimmed();
    if (p.startsWith("file://")) {
        p = QUrl(p).toLocalFile();
    }
#ifdef _WIN32
    if (p.length() >= 3 && p[0] == '/' && p[1].isLetter() && p[2] == ':') {
        p.remove(0, 1);
    }
#endif
    return QDir::fromNativeSeparators(p);
}

// --- 2. Traducción de herramientas a píldoras de actividad estilo OpenCode ---
inline QString formatNaturalToolStatus(const QString &toolName, const QString &targetSummary, bool isError) {
    const QString cleanFile = QFileInfo(targetSummary).fileName().isEmpty()
                              ? targetSummary
                              : QFileInfo(targetSummary).fileName();

    if (isError) {
        return QStringLiteral("▸ Error al ejecutar %1 sobre %2 (reintentando...)").arg(toolName, cleanFile);
    }
    if (toolName == "list_directory") {
        const QString dirName = (targetSummary.isEmpty() || targetSummary == ".") ? "directorio del proyecto" : cleanFile;
        return QStringLiteral("▸ Leyendo %1.").arg(dirName);
    }
    if (toolName == "read_file") {
        return QStringLiteral("▸ Analizando contenido del archivo %1").arg(cleanFile);
    }
    if (toolName == "write_file") {
        return QStringLiteral("▸ Creando archivo %1").arg(cleanFile);
    }
    if (toolName == "edit_file") {
        return QStringLiteral("▸ Modificando archivo %1").arg(cleanFile);
    }
    if (toolName == "web_search") {
        return QStringLiteral("▸ Realizando búsqueda en internet: \"%1\"").arg(targetSummary);
    }
    if (toolName == "http_fetch") {
        return QStringLiteral("▸ Descargando y leyendo URL: %1").arg(targetSummary);
    }
    if (toolName == "run_shell_command") {
        return QStringLiteral("▸ Ejecutando en terminal: `%1`").arg(targetSummary);
    }
    return QStringLiteral("▸ Ejecutando herramienta %1 (%2)").arg(toolName, targetSummary);
}

// --- 3. Monólogo interno siguiente según la herramienta recién ejecutada ---
inline QString nextMonologueForTool(const QString &toolName, const QString &targetSummary) {
    if (toolName == "list_directory") {
        return QStringLiteral("Agente: Analizando estructura del proyecto...");
    }
    if (toolName == "read_file") {
        return QStringLiteral("Agente: Inspeccionando código de %1...").arg(QFileInfo(targetSummary).fileName());
    }
    if (toolName == "web_search" || toolName == "http_fetch") {
        return QStringLiteral("Agente: Procesando información obtenida de internet...");
    }
    if (toolName == "write_file" || toolName == "edit_file") {
        return QStringLiteral("Agente: Verificando cambios aplicados en el archivo...");
    }
    return QStringLiteral("Agente: Evaluando salida de %1...").arg(toolName);
}

// --- 4. Cálculo automático de capas GPU (-ngl) en función del peso del GGUF y la VRAM ---
inline int calculateOptimalGpuLayers(const QString &currentModelDisplay, const QString &vramTelemetry) {
    // Extraer ruta real desde "Alias (/ruta/al/modelo.gguf)"
    QString modelPath = currentModelDisplay;
    const int openParen = currentModelDisplay.indexOf('(');
    const int closeParen = currentModelDisplay.lastIndexOf(')');
    if (openParen != -1 && closeParen > openParen) {
        modelPath = currentModelDisplay.mid(openParen + 1, closeParen - openParen - 1).trimmed();
    }

    QFileInfo fi(modelPath);
    if (!fi.exists()) return 99;

    const double modelSizeMB = static_cast<double>(fi.size()) / (1024.0 * 1024.0);
    const double requiredVramMB = modelSizeMB + 750.0; // Margen para KV Cache

    // Extraer VRAM total desde "5613 / 8176 MB"
    double totalVramMB = 8192.0;
    const QStringList parts = vramTelemetry.split('/');
    if (parts.size() == 2) {
        const QString totalStr = parts[1].trimmed().split(' ').first();
        bool ok = false;
        const double parsed = totalStr.toDouble(&ok);
        if (ok && parsed > 0.0) totalVramMB = parsed;
    }

    if (requiredVramMB <= totalVramMB) {
        return 99; // 100% offload en GPU
    }

    const double usableForWeightsMB = qMax(512.0, totalVramMB - 900.0);
    const double ratio = qBound(0.10, usableForWeightsMB / modelSizeMB, 0.95);
    return qMax(1, static_cast<int>(ratio * 36.0));
}

} // namespace ChatUiHelper
