// ============================================================================
// ARCHIVO: src/ui/viewmodels/EngineViewModel.cpp
// ============================================================================
#include "EngineViewModel.h"
#include "ChatUiHelper.h"

#include <QSettings>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QTimer>

EngineViewModel::EngineViewModel(AgentEngine *agentEngine, QObject *parent)
    : QObject(parent)
    , m_agentEngine(agentEngine)
    , m_engineManager(new EngineManager(this))
{
    loadSettings();
    m_agentEngine->setMaxContextTokens(m_maxContext);
    m_agentEngine->setTemperature(m_temperature);
    m_agentEngine->setTopP(m_topP);
    syncServerUrl();
}

void EngineViewModel::syncServerUrl() {
    if (m_currentEngine.compare("Ollama", Qt::CaseInsensitive) == 0) {
        m_agentEngine->setServerUrl(m_enginePath.startsWith("http") ? m_enginePath : "http://127.0.0.1:11434/v1/chat/completions");
    } else if (m_currentEngine.compare("LM Studio", Qt::CaseInsensitive) == 0) {
        m_agentEngine->setServerUrl(m_enginePath.startsWith("http") ? m_enginePath : "http://127.0.0.1:1234/v1/chat/completions");
    } else {
        m_agentEngine->setServerUrl(m_enginePath.startsWith("http") ? m_enginePath : "http://127.0.0.1:8080/v1/chat/completions");
    }
}

void EngineViewModel::setCurrentEngine(const QString &engine) {
    if (m_currentEngine == engine) return;
    m_currentEngine = engine;

    if (engine.compare("Ollama", Qt::CaseInsensitive) == 0 ||
        engine.compare("LM Studio", Qt::CaseInsensitive) == 0) {
        if (!m_enginePath.startsWith("http")) {
            m_enginePath.clear();
        }
    }
    syncServerUrl();
    emit currentEngineChanged();
    emit enginePathChanged();
    saveSettings();
}

void EngineViewModel::setEnginePath(const QString &path) {
    const QString clean = path.trimmed().startsWith("http") ? path.trimmed() : ChatUiHelper::normalizeFilePath(path);
    if (m_enginePath == clean) return;
    m_enginePath = clean;
    syncServerUrl();
    emit enginePathChanged();
    saveSettings();
}

void EngineViewModel::setMaxContext(int context) {
    if (m_maxContext == context) return;
    m_maxContext = context;
    m_agentEngine->setMaxContextTokens(context);
    emit maxContextChanged();
    saveSettings();
}

void EngineViewModel::setTemperature(double temp) {
    const double clamped = qBound(0.0, temp, 2.0);
    if (qFuzzyCompare(m_temperature, clamped)) return;
    m_temperature = clamped;
    m_agentEngine->setTemperature(m_temperature);
    emit inferenceParamsChanged();
    saveSettings();
}

void EngineViewModel::setTopP(double topP) {
    const double clamped = qBound(0.05, topP, 1.0);
    if (qFuzzyCompare(m_topP, clamped)) return;
    m_topP = clamped;
    m_agentEngine->setTopP(m_topP);
    emit inferenceParamsChanged();
    saveSettings();
}

void EngineViewModel::setGpuLayers(int layers) {
    const int clamped = qBound(0, layers, 128);
    if (m_gpuLayers == clamped) return;
    m_gpuLayers = clamped;
    emit inferenceParamsChanged();
    saveSettings();
}

int EngineViewModel::autoDetectGpuLayers(const QString &vramTelemetry) {
    const int optimal = ChatUiHelper::calculateOptimalGpuLayers(m_currentModel, vramTelemetry);
    setGpuLayers(optimal);
    return optimal;
}

void EngineViewModel::loadModel(const QString &alias, const QString &path) {
    const QString clean = ChatUiHelper::normalizeFilePath(path);
    const QString targetModel = alias + " (" + clean + ")";
    if (m_currentModel == targetModel) return;

    m_currentModel = targetModel;
    emit currentModelChanged();
    saveSettings();

    if (m_engineManager->isRunning() && m_currentEngine == "llama.cpp") {
        m_engineManager->stopServer();
        QTimer::singleShot(450, this, [this, clean]() {
            m_engineManager->startServer(m_enginePath, clean, m_gpuLayers, m_maxContext);
        });
    }
}

void EngineViewModel::addModel(const QString &path, const QString &alias) {
    const QString clean = ChatUiHelper::normalizeFilePath(path);
    if (clean.isEmpty() || alias.isEmpty()) return;
    QVariantMap modelData;
    modelData["path"] = clean;
    modelData["alias"] = alias;
    m_localModels.append(modelData);
    emit localModelsChanged();
    saveSettings();
}

void EngineViewModel::removeModel(int index) {
    if (index < 0 || index >= m_localModels.size()) return;
    QVariantMap removed = m_localModels.at(index).toMap();
    m_localModels.removeAt(index);

    if (m_currentModel.startsWith(removed["alias"].toString() + " (")) {
        if (!m_localModels.isEmpty()) {
            QVariantMap first = m_localModels.first().toMap();
            loadModel(first["alias"].toString(), first["path"].toString());
        } else {
            m_currentModel = QStringLiteral("Ninguno");
            emit currentModelChanged();
            if (m_engineManager->isRunning()) m_engineManager->stopServer();
        }
    }
    emit localModelsChanged();
    saveSettings();
}

void EngineViewModel::saveSettings() const {
    QSettings settings("FronterMind", "Harness");
    settings.setValue("engine", m_currentEngine);
    settings.setValue("enginePath", m_enginePath);
    settings.setValue("currentModel", m_currentModel);
    settings.setValue("maxContext", m_maxContext);
    settings.setValue("temperature", m_temperature);
    settings.setValue("topP", m_topP);
    settings.setValue("gpuLayers", m_gpuLayers);

    QJsonArray modelsArray;
    for (const QVariant &item : m_localModels) {
        QVariantMap map = item.toMap();
        QJsonObject obj;
        obj["path"] = ChatUiHelper::normalizeFilePath(map["path"].toString());
        obj["alias"] = map["alias"].toString();
        modelsArray.append(obj);
    }
    settings.setValue("models", QJsonDocument(modelsArray).toJson(QJsonDocument::Compact));
}

void EngineViewModel::loadSettings() {
    QSettings settings("FronterMind", "Harness");
    m_currentEngine = settings.value("engine", "llama.cpp").toString();
    const QString rawPath = settings.value("enginePath", "").toString();
    m_enginePath = rawPath.trimmed().startsWith("http") ? rawPath.trimmed() : ChatUiHelper::normalizeFilePath(rawPath);
    m_currentModel = settings.value("currentModel", "Ninguno").toString();
    m_maxContext = settings.value("maxContext", 4096).toInt();
    m_temperature = settings.value("temperature", 0.4).toDouble();
    m_topP = settings.value("topP", 0.95).toDouble();
    m_gpuLayers = settings.value("gpuLayers", 99).toInt();

    const QString modelsJson = settings.value("models", "").toString();
    if (!modelsJson.isEmpty()) {
        QJsonDocument doc = QJsonDocument::fromJson(modelsJson.toUtf8());
        if (doc.isArray()) {
            m_localModels.clear();
            for (const QJsonValue &val : doc.array()) {
                QJsonObject obj = val.toObject();
                QVariantMap map;
                map["path"] = ChatUiHelper::normalizeFilePath(obj["path"].toString());
                map["alias"] = obj["alias"].toString();
                m_localModels.append(map);
            }
        }
    }
}
