// ============================================================================
// ARCHIVO: src/ui/viewmodels/EngineViewModel.cpp
// ============================================================================
#include "EngineViewModel.h"
#include "ChatUiHelper.h"

#include <QSettings>
#include <QFileInfo>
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
    const int clamped = qBound(1024, context, 131072);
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

void EngineViewModel::addModel(const QString &path, const QString &alias) {
    const QString cleanPath = ChatUiHelper::normalizeFilePath(path);
    if (cleanPath.isEmpty()) return;

    const QString finalAlias = alias.trimmed().isEmpty()
                                   ? QFileInfo(cleanPath).completeBaseName()
                                   : alias.trimmed();

    QVariantMap entry;
    entry["alias"] = finalAlias;
    entry["path"] = cleanPath;
    m_localModels.append(entry);

    saveSettings();
    emit localModelsChanged();
}

void EngineViewModel::removeModel(int index) {
    if (index < 0 || index >= m_localModels.size()) return;
    m_localModels.removeAt(index);
    saveSettings();
    emit localModelsChanged();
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
