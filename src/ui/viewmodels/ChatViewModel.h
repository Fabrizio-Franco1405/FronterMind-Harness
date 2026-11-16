// ============================================================================
// ARCHIVO: src/ui/viewmodels/ChatViewModel.h
// RESPONSABILIDAD ÚNICA (SRP): Flujo de conversación, recepción de Streaming
// SSE, trazas de herramientas en vivo, adjuntos y carpeta Workspace.
// ============================================================================
#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include "agent/AgentEngine.h"
#include "EngineViewModel.h"

class ChatViewModel : public QObject {
    Q_OBJECT

    Q_PROPERTY(QStringList chatMessages READ chatMessages NOTIFY chatMessagesChanged)
    Q_PROPERTY(bool isGenerating READ isGenerating NOTIFY isGeneratingChanged)
    Q_PROPERTY(int usedTokens READ usedTokens NOTIFY tokensChanged)
    Q_PROPERTY(QString attachedFileName READ attachedFileName NOTIFY attachmentChanged)
    Q_PROPERTY(QString workspacePath READ workspacePath WRITE setWorkspacePath NOTIFY workspacePathChanged)

public:
    explicit ChatViewModel(AgentEngine *agentEngine, EngineViewModel *engineVM, QObject *parent = nullptr);

    QStringList chatMessages() const { return m_chatMessages; }
    bool isGenerating() const { return m_isGenerating; }
    int usedTokens() const { return m_usedTokens; }
    QString attachedFileName() const { return m_attachedFileName; }
    QString workspacePath() const { return m_agentEngine->workspaceDir(); }

    void setWorkspacePath(const QString &path);

    Q_INVOKABLE void sendMessage(const QString &text);
    Q_INVOKABLE void stopGeneration();
    Q_INVOKABLE void clearChat();
    Q_INVOKABLE void attachFile(const QString &path);
    Q_INVOKABLE void clearAttachment();
    Q_INVOKABLE void appendSystemMessage(const QString &msg);

signals:
    void chatMessagesChanged();
    void isGeneratingChanged();
    void tokensChanged();
    void attachmentChanged();
    void workspacePathChanged();

private:
    void removeTemporaryStatusBubble();

    AgentEngine *m_agentEngine = nullptr;
    EngineViewModel *m_engineVM = nullptr;

    QStringList m_chatMessages;
    bool m_isGenerating = false;
    int m_usedTokens = 0;

    QString m_attachedFileName;
    QString m_attachedFileContent;
};
