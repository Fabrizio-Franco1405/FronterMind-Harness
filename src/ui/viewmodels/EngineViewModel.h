// ============================================================================
// ARCHIVO: src/ui/viewmodels/EngineViewModel.h
// RESPONSABILIDAD ÚNICA (SRP): Gestión agnóstica del motor de inferencia,
// biblioteca de modelos GGUF, parámetros (Temp, TopP, -ngl) y sondeo de
// salud (/health) para carga en caliente.
// ============================================================================
#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QNetworkAccessManager>
#include <QTimer>
#include "agent/AgentEngine.h"
#include "llm/EngineManager.h"

class EngineViewModel : public QObject {
    Q_OBJECT

    Q_PROPERTY(QString currentEngine READ currentEngine WRITE setCurrentEngine NOTIFY currentEngineChanged)
    Q_PROPERTY(QString enginePath READ enginePath WRITE setEnginePath NOTIFY enginePathChanged)
    Q_PROPERTY(QString currentModel READ currentModel NOTIFY currentModelChanged)
    Q_PROPERTY(QVariantList localModels READ localModels NOTIFY localModelsChanged)
    Q_PROPERTY(QString modelsDir READ modelsDir NOTIFY modelsDirChanged)
    Q_PROPERTY(int maxContext READ maxContext WRITE setMaxContext NOTIFY maxContextChanged)
    Q_PROPERTY(double temperature READ temperature WRITE setTemperature NOTIFY inferenceParamsChanged)
    Q_PROPERTY(double topP READ topP WRITE setTopP NOTIFY inferenceParamsChanged)
    Q_PROPERTY(int gpuLayers READ gpuLayers WRITE setGpuLayers NOTIFY inferenceParamsChanged)
    Q_PROPERTY(bool isLoadingModel READ isLoadingModel NOTIFY isLoadingModelChanged)
    Q_PROPERTY(bool isManagedProcess READ isManagedProcess NOTIFY enginePathChanged)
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
    bool isLoadingModel() const { return m_isLoadingModel; }
    bool isManagedProcess() const;
    EngineManager* processManager() const { return m_engineManager; }

    void setCurrentEngine(const QString &engine);
    void setEnginePath(const QString &path);
    void setMaxContext(int context);
    void setTemperature(double temp);
    void setTopP(double topP);
    void setGpuLayers(int layers);

    Q_INVOKABLE void loadModel(const QString &alias, const QString &path);
    Q_INVOKABLE bool isValidGgufPath(const QString &path) const;
    Q_INVOKABLE void addModel(const QString &path, const QString &alias);
    Q_INVOKABLE void removeModel(int index);
    Q_INVOKABLE void renameModel(const QString &path, const QString &newAlias);
    Q_INVOKABLE QString modelsDir() const;
    Q_INVOKABLE void setModelsDir(const QString &dirPath);
    Q_INVOKABLE void browseModelsDir();
    Q_INVOKABLE void syncAppModels();
    Q_INVOKABLE bool uninstallAppModel(const QString &path);
    Q_INVOKABLE int autoDetectGpuLayers(const QString &vramTelemetry);

signals:
    void currentEngineChanged();
    void enginePathChanged();
    void currentModelChanged();
    void localModelsChanged();
    void modelsDirChanged();
    void maxContextChanged();
    void inferenceParamsChanged();
    void isLoadingModelChanged();

private:
    void loadSettings();
    void saveSettings() const;
    void syncServerUrl();

    void setIsLoadingModel(bool loading);
    void startHealthPolling();
    void stopHealthPolling();
    void checkServerHealth();

    AgentEngine *m_agentEngine = nullptr;
    EngineManager *m_engineManager = nullptr;
    QNetworkAccessManager *m_healthNet = nullptr;
    QTimer *m_healthTimer = nullptr;

    QString m_currentEngine = QStringLiteral("llama.cpp");
    QString m_enginePath;
    QString m_currentModel = QStringLiteral("Ninguno");
    QString m_pendingModelPath;
    QVariantList m_localModels;

    int m_maxContext = 4096;
    double m_temperature = 0.4;
    double m_topP = 0.95;
    int m_gpuLayers = 99;

    bool m_isLoadingModel = false;
    int m_healthAttempts = 0;
};
