// ============================================================================
// ARCHIVO: src/ui/viewmodels/EngineViewModel.h
// RESPONSABILIDAD ÚNICA (SRP): Gestión del motor de inferencia (llama.cpp,
// Ollama, LM Studio), biblioteca de modelos GGUF y parámetros (Temp, TopP, -ngl).
// ============================================================================
#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include "agent/AgentEngine.h"
#include "llm/EngineManager.h"

class EngineViewModel : public QObject {
    Q_OBJECT

    Q_PROPERTY(QString currentEngine READ currentEngine WRITE setCurrentEngine NOTIFY currentEngineChanged)
    Q_PROPERTY(QString enginePath READ enginePath WRITE setEnginePath NOTIFY enginePathChanged)
    Q_PROPERTY(QString currentModel READ currentModel NOTIFY currentModelChanged)
    Q_PROPERTY(QVariantList localModels READ localModels NOTIFY localModelsChanged)
    Q_PROPERTY(int maxContext READ maxContext WRITE setMaxContext NOTIFY maxContextChanged)
    Q_PROPERTY(double temperature READ temperature WRITE setTemperature NOTIFY inferenceParamsChanged)
    Q_PROPERTY(double topP READ topP WRITE setTopP NOTIFY inferenceParamsChanged)
    Q_PROPERTY(int gpuLayers READ gpuLayers WRITE setGpuLayers NOTIFY inferenceParamsChanged)
    Q_PROPERTY(EngineManager* processManager READ processManager CONSTANT)

public:
    explicit EngineViewModel(AgentEngine *agentEngine, QObject *parent = nullptr);

    QString currentEngine() const { return m_currentEngine; }
    QString enginePath() const { return m_enginePath; }
    QString currentModel() const { return m_currentModel; }
    QVariantList localModels() const { return m_localModels; }
    int maxContext() const { return m_maxContext; }
    double temperature() const { return m_temperature; }
    double topP() const { return m_topP; }
    int gpuLayers() const { return m_gpuLayers; }
    EngineManager* processManager() const { return m_engineManager; }

    void setCurrentEngine(const QString &engine);
    void setEnginePath(const QString &path);
    void setMaxContext(int context);
    void setTemperature(double temp);
    void setTopP(double topP);
    void setGpuLayers(int layers);

    Q_INVOKABLE void loadModel(const QString &alias, const QString &path);
    Q_INVOKABLE void addModel(const QString &path, const QString &alias);
    Q_INVOKABLE void removeModel(int index);
    Q_INVOKABLE int autoDetectGpuLayers(const QString &vramTelemetry);

signals:
    void currentEngineChanged();
    void enginePathChanged();
    void currentModelChanged();
    void localModelsChanged();
    void maxContextChanged();
    void inferenceParamsChanged();

private:
    void loadSettings();
    void saveSettings() const;
    void syncServerUrl();

    AgentEngine *m_agentEngine = nullptr;
    EngineManager *m_engineManager = nullptr;

    QString m_currentEngine = QStringLiteral("llama.cpp");
    QString m_enginePath;
    QString m_currentModel = QStringLiteral("Ninguno");
    QVariantList m_localModels;

    int m_maxContext = 4096;
    double m_temperature = 0.4;
    double m_topP = 0.95;
    int m_gpuLayers = 99;
};
