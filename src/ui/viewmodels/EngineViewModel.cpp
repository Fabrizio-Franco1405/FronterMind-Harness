// ============================================================================
// ARCHIVO: src/ui/viewmodels/EngineViewModel.cpp
// ============================================================================
#include "EngineViewModel.h"
#include "ChatUiHelper.h"

#include <QSettings>
#include <QFileInfo>
#include <QDir>
#include <QDirIterator>
#include <QStandardPaths>
#include <QFileDialog>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QUrl>

EngineViewModel::EngineViewModel(AgentEngine *agentEngine, QObject *parent)
    : QObject(parent)
    , m_agentEngine(agentEngine)
    , m_engineManager(new EngineManager(this))
    , m_healthNet(new QNetworkAccessManager(this))
    , m_healthTimer(new QTimer(this))
{
    m_healthTimer->setInterval(400);
    connect(m_healthTimer, &QTimer::timeout, this, &EngineViewModel::checkServerHealth);

    connect(m_engineManager, &EngineManager::runningChanged, this, [this]() {
        if (!m_engineManager->isRunning()) {
            // Si había un cambio de modelo en caliente pendiente, arrancarlo ahora que el puerto quedó libre
            if (!m_pendingModelPath.isEmpty()) {
                const QString nextPath = m_pendingModelPath;
                m_pendingModelPath.clear();
                m_engineManager->startServer(m_enginePath, nextPath, m_gpuLayers, m_maxContext);
                startHealthPolling();
            } else {
                stopHealthPolling();
            }
        }
    });

    loadSettings();
    syncAppModels();
    syncServerUrl();
    m_agentEngine->setMaxContextTokens(m_maxContext);
    m_agentEngine->setTemperature(m_temperature);
    m_agentEngine->setTopP(m_topP);
}

bool EngineViewModel::isManagedProcess() const {
    return !m_enginePath.startsWith("http://", Qt::CaseInsensitive) &&
           !m_enginePath.startsWith("https://", Qt::CaseInsensitive);
}

void EngineViewModel::setCurrentEngine(const QString &engine) {
    if (m_currentEngine == engine) return;
    m_currentEngine = engine;
    syncServerUrl();
    m_agentEngine->resetModelCapabilities();
    if (!isManagedProcess()) {
        stopHealthPolling();
    }
    saveSettings();
    emit currentEngineChanged();
}

void EngineViewModel::setEnginePath(const QString &path) {
    const QString clean = ChatUiHelper::normalizeFilePath(path);
    if (m_enginePath == clean) return;
    m_enginePath = clean;
    syncServerUrl();
    if (!isManagedProcess()) {
        stopHealthPolling();
    }
    saveSettings();
    emit enginePathChanged();
}

void EngineViewModel::setMaxContext(int context) {
    const int clamped = qBound(1024, context, 1048576);
    if (m_maxContext == clamped) return;
    m_maxContext = clamped;
    m_agentEngine->setMaxContextTokens(m_maxContext);
    saveSettings();
    emit maxContextChanged();
}

void EngineViewModel::setTemperature(double temp) {
    const double clamped = qBound(0.0, temp, 2.0);
    if (qFuzzyCompare(m_temperature, clamped)) return;
    m_temperature = clamped;
    m_agentEngine->setTemperature(m_temperature);
    saveSettings();
    emit inferenceParamsChanged();
}

void EngineViewModel::setTopP(double topP) {
    const double clamped = qBound(0.05, topP, 1.0);
    if (qFuzzyCompare(m_topP, clamped)) return;
    m_topP = clamped;
    m_agentEngine->setTopP(m_topP);
    saveSettings();
    emit inferenceParamsChanged();
}

void EngineViewModel::setGpuLayers(int layers) {
    const int clamped = qBound(0, layers, 999);
    if (m_gpuLayers == clamped) return;
    m_gpuLayers = clamped;
    saveSettings();
    emit inferenceParamsChanged();
}

void EngineViewModel::loadModel(const QString &alias, const QString &path) {
    const QString cleanPath = ChatUiHelper::normalizeFilePath(path);
    m_currentModel = QStringLiteral("%1 (%2)").arg(alias, QFileInfo(cleanPath).fileName());
    m_agentEngine->resetModelCapabilities();
    saveSettings();
    emit currentModelChanged();

    if (isManagedProcess()) {
        if (m_engineManager->isRunning()) {
            // Encolar el nuevo modelo y detener el actual; runningChanged lanzará el nuevo al cerrarse
            m_pendingModelPath = cleanPath;
            setIsLoadingModel(true);
            m_engineManager->stopServer();
        } else {
            m_pendingModelPath.clear();
            m_engineManager->startServer(m_enginePath, cleanPath, m_gpuLayers, m_maxContext);
            startHealthPolling();
        }
    } else {
        stopHealthPolling();
    }
}

bool EngineViewModel::isValidGgufPath(const QString &path) const {
    const QString cleanPath = ChatUiHelper::normalizeFilePath(path);
    if (cleanPath.isEmpty()) return false;
    const QFileInfo fi(cleanPath);
    return fi.exists() && fi.isFile() && cleanPath.endsWith(QStringLiteral(".gguf"), Qt::CaseInsensitive);
}

void EngineViewModel::addModel(const QString &path, const QString &alias) {
    const QString cleanPath = ChatUiHelper::normalizeFilePath(path);
    if (!isValidGgufPath(cleanPath)) return;

    const QString finalAlias = alias.trimmed().isEmpty()
                                   ? QFileInfo(cleanPath).completeBaseName()
                                   : alias.trimmed();

    for (const QVariant &v : m_localModels) {
        if (v.toMap().value("path").toString() == cleanPath) return;
    }
    QVariantMap entry;
    entry["alias"] = finalAlias;
    entry["path"] = cleanPath;
    entry["source"] = QStringLiteral("external");
    m_localModels.append(entry);

    saveSettings();
    emit localModelsChanged();
}

void EngineViewModel::removeModel(int index) {
    if (index < 0 || index >= m_localModels.size()) return;
    if (m_localModels.at(index).toMap().value("source").toString() == QStringLiteral("app")) return;
    m_localModels.removeAt(index);
    saveSettings();
    emit localModelsChanged();
}

void EngineViewModel::renameModel(const QString &path, const QString &newAlias) {
    const QString trimmed = newAlias.trimmed();
    if (trimmed.isEmpty()) return;
    for (int i = 0; i < m_localModels.size(); ++i) {
        QVariantMap m = m_localModels.at(i).toMap();
        if (m.value("path").toString() == path) {
            m["alias"] = trimmed;
            m_localModels[i] = m;
            saveSettings();
            emit localModelsChanged();
            return;
        }
    }
}

QString EngineViewModel::modelsDir() const {
    QSettings s(QStringLiteral("FronterMind"), QStringLiteral("Harness"));
    const QString defaultDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/models");
    const QString configured = s.value(QStringLiteral("hub/modelsDir"), defaultDir).toString().trimmed();
    return configured.isEmpty() ? defaultDir : configured;
}

void EngineViewModel::browseModelsDir() {
    const QString chosen = QFileDialog::getExistingDirectory(nullptr, QString(), modelsDir());
    if (!chosen.isEmpty()) {
        setModelsDir(chosen);
    }
}

void EngineViewModel::setModelsDir(const QString &dirPath) {
    const QString clean = ChatUiHelper::normalizeFilePath(dirPath);
    if (clean.isEmpty() || clean == modelsDir()) return;
    QSettings s(QStringLiteral("FronterMind"), QStringLiteral("Harness"));
    s.setValue(QStringLiteral("hub/modelsDir"), clean);
    emit modelsDirChanged();
    syncAppModels();
}

void EngineViewModel::syncAppModels() {
    const QString root = modelsDir();
    QDir rootDir(root);
    if (!rootDir.exists()) rootDir.mkpath(QStringLiteral("."));

    // 1. Eliminar modelos de app que ya no existen en disco
    QVariantList cleaned;
    QHash<QString, QString> existingAliases;
    for (const QVariant &v : m_localModels) {
        QVariantMap m = v.toMap();
        const QString p = m.value("path").toString();
        const QString srcType = m.value("source", QStringLiteral("external")).toString();
        if (srcType == QStringLiteral("app") && !QFileInfo::exists(p)) {
            continue;
        }
        m["source"] = srcType;
        existingAliases.insert(p, m.value("alias").toString());
        cleaned.append(m);
    }

    // 2. Registrar automáticamente cualquier .gguf instalado en la carpeta de la app
    QDirIterator it(root, QStringList{QStringLiteral("*.gguf")}, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString fullPath = it.next();
        if (!existingAliases.contains(fullPath)) {
            QVariantMap entry;
            entry["alias"] = QFileInfo(fullPath).fileName();
            entry["path"] = fullPath;
            entry["source"] = QStringLiteral("app");
            cleaned.append(entry);
        }
    }

    m_localModels = cleaned;
    saveSettings();
    emit localModelsChanged();
}

bool EngineViewModel::uninstallAppModel(const QString &path) {
    const bool removed = QFile::remove(path);
    QFile::remove(path + QStringLiteral(".part"));

    QDir dir = QFileInfo(path).dir();
    if (dir.isEmpty()) {
        const QString name = dir.dirName();
        if (dir.cdUp()) {
            dir.rmdir(name);
            if (dir.isEmpty()) {
                const QString parentName = dir.dirName();
                if (dir.cdUp()) dir.rmdir(parentName);
            }
        }
    }
    syncAppModels();
    return removed;
}

int EngineViewModel::autoDetectGpuLayers(const QString &vramTelemetry) {
    static const QRegularExpression rx(R"(/\s*(\d+)\s*MB)");
    const auto match = rx.match(vramTelemetry);
    if (match.hasMatch()) {
        const int totalMb = match.captured(1).toInt();
        int recommended = 0;
        if (totalMb >= 12000)      recommended = 99;
        else if (totalMb >= 7500)  recommended = 35;
        else if (totalMb >= 3800)  recommended = 20;
        setGpuLayers(recommended);
        return recommended;
    }
    return m_gpuLayers;
}

void EngineViewModel::syncServerUrl() {
    if (!isManagedProcess()) {
        QString baseUrl = m_enginePath.trimmed();
        while (baseUrl.endsWith('/')) baseUrl.chop(1);
        if (!baseUrl.endsWith("/v1/chat/completions")) {
            baseUrl += QStringLiteral("/v1/chat/completions");
        }
        m_agentEngine->setServerUrl(baseUrl);
        return;
    }

    if (m_currentEngine == "Ollama") {
        m_agentEngine->setServerUrl(QStringLiteral("http://127.0.0.1:11434/v1/chat/completions"));
    } else if (m_currentEngine == "LM Studio") {
        m_agentEngine->setServerUrl(QStringLiteral("http://127.0.0.1:1234/v1/chat/completions"));
    } else {
        m_agentEngine->setServerUrl(QStringLiteral("http://127.0.0.1:8080/v1/chat/completions"));
    }
}

void EngineViewModel::saveSettings() const {
    QSettings s("FronterMind", "Harness");
    s.setValue("engine/current", m_currentEngine);
    s.setValue("engine/path", m_enginePath);
    s.setValue("engine/currentModel", m_currentModel);
    s.setValue("engine/maxContext", m_maxContext);
    s.setValue("engine/temperature", m_temperature);
    s.setValue("engine/topP", m_topP);
    s.setValue("engine/gpuLayers", m_gpuLayers);
    s.setValue("engine/localModels", m_localModels);
}

void EngineViewModel::loadSettings() {
    QSettings s("FronterMind", "Harness");

    auto readSetting = [&s](const QString &newKey, const QString &oldKey, const QVariant &fallback) -> QVariant {
        if (s.contains(newKey)) return s.value(newKey);
        if (s.contains(oldKey)) return s.value(oldKey);
        return fallback;
    };

    m_currentEngine = readSetting("engine/current",      "currentEngine", "llama.cpp").toString();
    m_enginePath    = readSetting("engine/path",         "enginePath",    "/usr/bin/llama-server").toString();
    m_currentModel  = readSetting("engine/currentModel", "currentModel",  "Ninguno").toString();
    m_maxContext    = readSetting("engine/maxContext",   "maxContext",    4096).toInt();
    m_temperature   = readSetting("engine/temperature",  "temperature",   0.4).toDouble();
    m_topP          = readSetting("engine/topP",         "topP",          0.95).toDouble();
    m_gpuLayers     = readSetting("engine/gpuLayers",    "gpuLayers",     99).toInt();
    m_localModels   = readSetting("engine/localModels",  "localModels",   QVariantList()).toList();
}

// ============================================================================
// SECCIÓN: SONDEO DE SALUD (/health) PARA CARGA EN CALIENTE DEL MODELO
// ============================================================================
void EngineViewModel::setIsLoadingModel(bool loading) {
    if (m_isLoadingModel != loading) {
        m_isLoadingModel = loading;
        emit isLoadingModelChanged();
    }
}

void EngineViewModel::startHealthPolling() {
    m_healthAttempts = 0;
    setIsLoadingModel(true);
    m_healthTimer->start();
    checkServerHealth();
}

void EngineViewModel::stopHealthPolling() {
    if (m_healthTimer->isActive()) {
        m_healthTimer->stop();
    }
    setIsLoadingModel(false);
}

void EngineViewModel::checkServerHealth() {
    if (++m_healthAttempts > 150 || !m_engineManager->isRunning()) {
        stopHealthPolling();
        return;
    }

    QUrl healthUrl(m_agentEngine->serverUrl());
    healthUrl.setPath(QStringLiteral("/health"));

    QNetworkRequest req(healthUrl);
    req.setTransferTimeout(1000);

    QNetworkReply *reply = m_healthNet->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        const int httpCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();

        if (reply->error() == QNetworkReply::NoError && httpCode == 200) {
            stopHealthPolling();
        }
    });
}
