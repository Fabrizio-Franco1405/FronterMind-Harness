// ============================================================================
// ARCHIVO: src/ui/viewmodels/McpViewModel.cpp
// ============================================================================
#include "McpViewModel.h"

#include <QProcess>
#include <QSettings>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QTimer>

McpViewModel::McpViewModel(AgentEngine *agentEngine, QObject *parent)
    : QObject(parent)
    , m_agentEngine(agentEngine)
{
    loadSettings();
}

bool McpViewModel::connectMcpServer(const QString &name, const QString &commandLine) {
    const QString cleanName = name.trimmed();
    const QString cleanCmd  = commandLine.trimmed();
    QStringList parts = QProcess::splitCommand(cleanCmd);
    if (cleanName.isEmpty() || parts.isEmpty()) return false;

    const QString binary = parts.takeFirst();
    QString err;
    const bool ok = m_agentEngine->addMcpServer(cleanName, binary, parts, err);
    if (ok) {
        bool exists = false;
        for (const QVariant &v : m_mcpServers) {
            if (v.toMap()["name"].toString() == cleanName) {
                exists = true;
                break;
            }
        }
        if (!exists) {
            QVariantMap mcpMap;
            mcpMap["name"] = cleanName;
            mcpMap["command"] = cleanCmd;
            m_mcpServers.append(mcpMap);
            emit mcpServersChanged();
            saveSettings();
        }
        emit toolsChanged();
    } else {
        emit mcpError(QStringLiteral("Error al conectar MCP '%1' -> %2").arg(cleanName, err));
    }
    return ok;
}

void McpViewModel::removeMcpServer(int index) {
    if (index < 0 || index >= m_mcpServers.size()) return;
    m_mcpServers.removeAt(index);
    emit mcpServersChanged();
    saveSettings();
}

void McpViewModel::saveSettings() const {
    QSettings settings("FronterMind", "Harness");
    QJsonArray mcpArray;
    for (const QVariant &item : m_mcpServers) {
        QVariantMap map = item.toMap();
        QJsonObject obj;
        obj["name"] = map["name"].toString();
        obj["command"] = map["command"].toString();
        mcpArray.append(obj);
    }
    settings.setValue("mcpServers", QJsonDocument(mcpArray).toJson(QJsonDocument::Compact));
}

void McpViewModel::loadSettings() {
    QSettings settings("FronterMind", "Harness");
    const QString mcpJson = settings.value("mcpServers", "").toString();
    if (mcpJson.isEmpty()) return;

    QJsonDocument doc = QJsonDocument::fromJson(mcpJson.toUtf8());
    if (doc.isArray()) {
        m_mcpServers.clear();
        for (const QJsonValue &val : doc.array()) {
            QJsonObject obj = val.toObject();
            const QString name = obj["name"].toString();
            const QString cmd  = obj["command"].toString();
            if (!name.isEmpty() && !cmd.isEmpty()) {
                QVariantMap map;
                map["name"] = name;
                map["command"] = cmd;
                m_mcpServers.append(map);
                QTimer::singleShot(500, this, [this, name, cmd]() {
                    connectMcpServer(name, cmd);
                });
            }
        }
    }
}
