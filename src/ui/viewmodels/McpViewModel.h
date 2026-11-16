// ============================================================================
// ARCHIVO: src/ui/viewmodels/McpViewModel.h
// RESPONSABILIDAD ÚNICA (SRP): Conexión, persistencia y listado de servidores
// MCP (Model Context Protocol) y herramientas registradas.
// ============================================================================
#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include "agent/AgentEngine.h"

class McpViewModel : public QObject {
    Q_OBJECT

    Q_PROPERTY(QVariantList activeTools READ activeTools NOTIFY toolsChanged)
    Q_PROPERTY(QVariantList mcpServers READ mcpServers NOTIFY mcpServersChanged)

public:
    explicit McpViewModel(AgentEngine *agentEngine, QObject *parent = nullptr);

    QVariantList activeTools() const { return m_agentEngine->activeToolsMetadata(); }
    QVariantList mcpServers() const { return m_mcpServers; }

    Q_INVOKABLE bool connectMcpServer(const QString &name, const QString &commandLine);
    Q_INVOKABLE void removeMcpServer(int index);

signals:
    void toolsChanged();
    void mcpServersChanged();
    void mcpError(const QString &message);

private:
    void loadSettings();
    void saveSettings() const;

    AgentEngine *m_agentEngine = nullptr;
    QVariantList m_mcpServers;
};
