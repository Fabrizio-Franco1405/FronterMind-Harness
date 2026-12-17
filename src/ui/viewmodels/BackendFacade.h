// ============================================================================
// ARCHIVO: src/ui/viewmodels/BackendFacade.h
// PATRÓN FACADE (MVVM): Expone los 4 ViewModels modulares bajo el contexto
// "backend" para que todas las vistas QML funcionen sin errores de enlace.
// ============================================================================
#pragma once

#include <QObject>
#include "EngineViewModel.h"
#include "ChatViewModel.h"
#include "McpViewModel.h"
#include "TelemetryViewModel.h"

class BackendFacade : public QObject {
    Q_OBJECT

    // --- Delegación a EngineViewModel ---
    Q_PROPERTY(QStringList availableEngines READ availableEngines CONSTANT)
    Q_PROPERTY(QString currentEngine READ currentEngine WRITE setCurrentEngine NOTIFY currentEngineChanged)
    Q_PROPERTY(QString enginePath READ enginePath WRITE setEnginePath NOTIFY enginePathChanged)
    Q_PROPERTY(QString currentModel READ currentModel NOTIFY currentModelChanged)
    Q_PROPERTY(QVariantList localModels READ localModels NOTIFY localModelsChanged)
    Q_PROPERTY(int maxContext READ maxContext WRITE setMaxContext NOTIFY maxContextChanged)
    Q_PROPERTY(double temperature READ temperature WRITE setTemperature NOTIFY inferenceParamsChanged)
    Q_PROPERTY(double topP READ topP WRITE setTopP NOTIFY inferenceParamsChanged)
    Q_PROPERTY(int gpuLayers READ gpuLayers WRITE setGpuLayers NOTIFY inferenceParamsChanged)
    Q_PROPERTY(bool isLoadingModel READ isLoadingModel NOTIFY isLoadingModelChanged)
    Q_PROPERTY(EngineManager* engineManager READ engineManager CONSTANT)

    // --- Delegación a ChatViewModel ---
    Q_PROPERTY(QStringList chatMessages READ chatMessages NOTIFY chatMessagesChanged)
    Q_PROPERTY(bool isGenerating READ isGenerating NOTIFY isGeneratingChanged)
    Q_PROPERTY(int usedTokens READ usedTokens NOTIFY tokensChanged)
    Q_PROPERTY(QString attachedFileName READ attachedFileName NOTIFY attachmentChanged)
    Q_PROPERTY(QString workspacePath READ workspacePath WRITE setWorkspacePath NOTIFY workspacePathChanged)

    // --- Delegación a McpViewModel ---
    Q_PROPERTY(QVariantList activeTools READ activeTools NOTIFY toolsChanged)
    Q_PROPERTY(QVariantList mcpServers READ mcpServers NOTIFY mcpServersChanged)

    // --- Delegación a TelemetryViewModel ---
    Q_PROPERTY(QString cpuUsage READ cpuUsage NOTIFY telemetryChanged)
    Q_PROPERTY(QString ramUsage READ ramUsage NOTIFY telemetryChanged)
    Q_PROPERTY(QString vramUsage READ vramUsage NOTIFY telemetryChanged)
    Q_PROPERTY(QString appMemory READ appMemory NOTIFY telemetryChanged)

public:
    BackendFacade(EngineViewModel *engineVM,
                  ChatViewModel *chatVM,
                  McpViewModel *mcpVM,
                  TelemetryViewModel *telemetryVM,
                  QObject *parent = nullptr)
        : QObject(parent)
        , m_engine(engineVM)
        , m_chat(chatVM)
        , m_mcp(mcpVM)
        , m_telemetry(telemetryVM)
    {
        connect(m_engine, &EngineViewModel::currentEngineChanged,   this, &BackendFacade::currentEngineChanged);
        connect(m_engine, &EngineViewModel::enginePathChanged,      this, &BackendFacade::enginePathChanged);
        connect(m_engine, &EngineViewModel::currentModelChanged,    this, &BackendFacade::currentModelChanged);
        connect(m_engine, &EngineViewModel::localModelsChanged,     this, &BackendFacade::localModelsChanged);
        connect(m_engine, &EngineViewModel::maxContextChanged,      this, &BackendFacade::maxContextChanged);
        connect(m_engine, &EngineViewModel::inferenceParamsChanged, this, &BackendFacade::inferenceParamsChanged);
        connect(m_engine, &EngineViewModel::isLoadingModelChanged,  this, &BackendFacade::isLoadingModelChanged);

        connect(m_chat, &ChatViewModel::chatMessagesChanged,  this, &BackendFacade::chatMessagesChanged);
        connect(m_chat, &ChatViewModel::isGeneratingChanged,  this, &BackendFacade::isGeneratingChanged);
        connect(m_chat, &ChatViewModel::tokensChanged,        this, &BackendFacade::tokensChanged);
        connect(m_chat, &ChatViewModel::attachmentChanged,    this, &BackendFacade::attachmentChanged);
        connect(m_chat, &ChatViewModel::workspacePathChanged, this, &BackendFacade::workspacePathChanged);

        connect(m_mcp, &McpViewModel::toolsChanged,      this, &BackendFacade::toolsChanged);
        connect(m_mcp, &McpViewModel::mcpServersChanged, this, &BackendFacade::mcpServersChanged);

        connect(m_telemetry, &TelemetryViewModel::telemetryChanged, this, &BackendFacade::telemetryChanged);
    }

    QStringList availableEngines() const { return {QStringLiteral("llama.cpp"), QStringLiteral("Ollama"), QStringLiteral("LM Studio")}; }
    QString currentEngine() const        { return m_engine->currentEngine(); }
    QString enginePath() const           { return m_engine->enginePath(); }
    QString currentModel() const         { return m_engine->currentModel(); }
    QVariantList localModels() const     { return m_engine->localModels(); }
    int maxContext() const               { return m_engine->maxContext(); }
    double temperature() const           { return m_engine->temperature(); }
    double topP() const                  { return m_engine->topP(); }
    int gpuLayers() const                { return m_engine->gpuLayers(); }
    bool isLoadingModel() const          { return m_engine->isLoadingModel(); }
    EngineManager* engineManager() const { return m_engine->processManager(); }

    void setCurrentEngine(const QString &e) { m_engine->setCurrentEngine(e); }
    void setEnginePath(const QString &p)    { m_engine->setEnginePath(p); }
    void setMaxContext(int c)               { m_engine->setMaxContext(c); }
    void setTemperature(double t)           { m_engine->setTemperature(t); }
    void setTopP(double p)                  { m_engine->setTopP(p); }
    void setGpuLayers(int l)                { m_engine->setGpuLayers(l); }

    QStringList chatMessages() const        { return m_chat->chatMessages(); }
    bool isGenerating() const               { return m_chat->isGenerating(); }
    int usedTokens() const                  { return m_chat->usedTokens(); }
    QString attachedFileName() const        { return m_chat->attachedFileName(); }
    QString workspacePath() const           { return m_chat->workspacePath(); }
    Q_INVOKABLE void setWorkspacePath(const QString &p) { m_chat->setWorkspacePath(p); }

    QVariantList activeTools() const        { return m_mcp->activeTools(); }
    QVariantList mcpServers() const         { return m_mcp->mcpServers(); }

    QString cpuUsage() const                { return m_telemetry->cpuUsage(); }
    QString ramUsage() const                { return m_telemetry->ramUsage(); }
    QString vramUsage() const               { return m_telemetry->vramUsage(); }
    QString appMemory() const               { return m_telemetry->appMemory(); }

    Q_INVOKABLE void sendMessage(const QString &text)              { m_chat->sendMessage(text); }
    Q_INVOKABLE void regenerateLastResponse()                      { m_chat->regenerateLastResponse(); }
    Q_INVOKABLE void copyMessageToClipboard(const QString &rawMsg) { m_chat->copyMessageToClipboard(rawMsg); }
    Q_INVOKABLE void stopGeneration()                              { m_chat->stopGeneration(); }
    Q_INVOKABLE void clearChat()                                   { m_chat->clearChat(); }
    Q_INVOKABLE void attachFile(const QString &path)               { m_chat->attachFile(path); }
    Q_INVOKABLE void clearAttachment()                             { m_chat->clearAttachment(); }

    Q_INVOKABLE void loadModel(const QString &alias, const QString &path) { m_engine->loadModel(alias, path); }
    Q_INVOKABLE void addModel(const QString &path, const QString &alias)  { m_engine->addModel(path, alias); }
    Q_INVOKABLE void removeModel(int index)                               { m_engine->removeModel(index); }
    Q_INVOKABLE int autoDetectGpuLayers()                                 { return m_engine->autoDetectGpuLayers(m_telemetry->vramUsage()); }

    Q_INVOKABLE bool connectMcpServer(const QString &name, const QString &cmd) { return m_mcp->connectMcpServer(name, cmd); }
    Q_INVOKABLE void removeMcpServer(int index)                                { m_mcp->removeMcpServer(index); }

signals:
    void currentEngineChanged();
    void enginePathChanged();
    void currentModelChanged();
    void localModelsChanged();
    void maxContextChanged();
    void inferenceParamsChanged();
    void isLoadingModelChanged();
    void chatMessagesChanged();
    void isGeneratingChanged();
    void tokensChanged();
    void attachmentChanged();
    void workspacePathChanged();
    void toolsChanged();
    void mcpServersChanged();
    void telemetryChanged();

private:
    EngineViewModel    *m_engine    = nullptr;
    ChatViewModel      *m_chat      = nullptr;
    McpViewModel       *m_mcp       = nullptr;
    TelemetryViewModel *m_telemetry = nullptr;
};
