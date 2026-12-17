// ============================================================================
// ARCHIVO: src/core/agent/AgentEngine.h
// RESPONSABILIDAD ÚNICA (SRP): Orquestador de inferencia LLM, Streaming SSE,
// sondeo agnóstico de capacidades (/props) y ejecución de herramientas/MCP.
// ============================================================================
#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPointer>
#include <QJsonArray>
#include <QList>

#include "context/ConversationMemory.h"
#include "tools/ToolRegistry.h"
#include "mcp/McpClient.h"

class AgentEngine : public QObject {
    Q_OBJECT

public:
    explicit AgentEngine(QObject *parent = nullptr);
    ~AgentEngine() override = default;

    // --- SECCIÓN 1: ACCIONES PRINCIPALES DE INFERENCIA ---
    void sendMessage(const QString &modelName, const QString &text);
    void stopGeneration();
    void clearMemory();

    // --- SECCIÓN 2: CONFIGURACIÓN DE CONTEXTO Y WORKSPACE ---
    void setMaxContextTokens(int maxTokens);
    void setWorkspaceDir(const QString &dirPath);
    QString workspaceDir() const { return m_workspaceDir; }

    void setSystemPrompt(const QString &prompt);
    QString systemPrompt() const { return m_memory.systemPrompt(); }

    // --- SECCIÓN 3: SERVIDOR, PARÁMETROS Y CAPACIDADES AGNÓSTICAS ---
    void setServerUrl(const QString &url) { m_serverUrl = url; }
    QString serverUrl() const { return m_serverUrl; }
    void setApiKey(const QString &apiKey) { m_apiKey = apiKey.trimmed(); }
    QString apiKey() const { return m_apiKey; }

    void setTemperature(double temp) { m_temperature = qBound(0.0, temp, 2.0); }
    double temperature() const { return m_temperature; }

    void setTopP(double topP) { m_topP = qBound(0.05, topP, 1.0); }
    double topP() const { return m_topP; }

    // Restablece el sondeo de capacidades al cambiar de modelo o de motor
    void resetModelCapabilities() {
        m_toolsCapabilityProbed = false;
        m_modelSupportsTools = true;
    }

    // --- SECCIÓN 4: GESTIÓN DE HERRAMIENTAS Y SERVIDORES MCP ---
    bool addMcpServer(const QString &name, const QString &command, const QStringList &args, QString &errorOut);
    QVariantList activeToolsMetadata() const { return m_toolRegistry.getRegisteredToolsMetadata(); }
    ToolRegistry& toolRegistry() { return m_toolRegistry; }

signals:
    // --- SECCIÓN 5: SEÑALES REACTIVAS DE CICLO DE VIDA Y STREAMING SSE ---
    void startedGenerating();
    void streamChunkReceived(const QString &partialContent);
    void messageReceived(const QString &response);
    void errorOccurred(const QString &error);
    void finishedGenerating();
    void tokensUpdated(int promptTokens, int completionTokens, int totalTokens);
    void toolActionLogged(const QString &toolName, const QString &targetSummary, const QString &resultPreview, bool isError);

private:
    // --- SECCIÓN 6: MÉTODOS INTERNOS DEL CICLO AGÉNTICO ---
    void probeServerCapabilitiesAndRun(int remainingSteps);
    void performInferenceStep(int remainingSteps);
    void updateSystemPromptWithWorkspace();

    static QString stripThinkingBlocks(const QString &text);
    static QString summarizeToolArgs(const QString &toolName, const QString &argsJson);
    static QList<ToolCallData> extractXmlToolCalls(QString &contentInOut);

    // --- SECCIÓN 7: ESTADO INTERNO ---
    QNetworkAccessManager *m_networkManager = nullptr;
    QPointer<QNetworkReply> m_activeReply = nullptr;
    QByteArray m_sseBuffer;
    QString m_streamedContent;
    QJsonArray m_streamedToolCalls;
    QString m_activeModel = QStringLiteral("Local");
    QString m_apiKey;

    ConversationMemory m_memory;
    ToolRegistry m_toolRegistry;
    QList<McpClient*> m_mcpClients;

    QString m_workspaceDir;
    QString m_serverUrl = QStringLiteral("http://127.0.0.1:8080/v1/chat/completions");
    double m_temperature = 0.4;
    double m_topP = 0.95;

    bool m_toolsCapabilityProbed = false;
    bool m_modelSupportsTools = true;
};
