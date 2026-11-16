// ============================================================================
// ARCHIVO: src/ui/viewmodels/ChatViewModel.cpp
// ============================================================================
#include "ChatViewModel.h"
#include "ChatUiHelper.h"

#include <QFile>
#include <QFileInfo>
#include <QSettings>

ChatViewModel::ChatViewModel(AgentEngine *agentEngine, EngineViewModel *engineVM, QObject *parent)
    : QObject(parent)
    , m_agentEngine(agentEngine)
    , m_engineVM(engineVM)
{
    QSettings settings("FronterMind", "Harness");
    const QString savedWs = ChatUiHelper::normalizeFilePath(settings.value("workspacePath", "").toString());
    if (!savedWs.isEmpty()) {
        m_agentEngine->setWorkspaceDir(savedWs);
    }

    connect(m_agentEngine, &AgentEngine::startedGenerating, this, [this]() {
        m_isGenerating = true;
        emit isGeneratingChanged();
        m_chatMessages.append("Agente: Analizando solicitud y planificando pasos...");
        emit chatMessagesChanged();
    });

    connect(m_agentEngine, &AgentEngine::toolActionLogged, this,
            [this](const QString &toolName, const QString &targetSummary, const QString &resultPreview, bool isError) {
        Q_UNUSED(resultPreview);
        const QString stepLine = "Tool: " + ChatUiHelper::formatNaturalToolStatus(toolName, targetSummary, isError);
        const QString nextThought = ChatUiHelper::nextMonologueForTool(toolName, targetSummary);

        if (!m_chatMessages.isEmpty() && m_chatMessages.last().startsWith("Agente: ")) {
            const int lastIdx = m_chatMessages.size() - 1;
            m_chatMessages.insert(lastIdx, stepLine);
            m_chatMessages.last() = nextThought;
        } else {
            m_chatMessages.append(stepLine);
            m_chatMessages.append(nextThought);
        }
        emit chatMessagesChanged();
    });

    connect(m_agentEngine, &AgentEngine::streamChunkReceived, this, [this](const QString &partialContent) {
        if (partialContent.contains("<think>") && !partialContent.contains("</think>")) {
            QString rawThought = partialContent;
            rawThought.remove("<think>");
            const QStringList lines = rawThought.trimmed().split('\n', Qt::SkipEmptyParts);
            const QString lastLine = lines.isEmpty() ? QStringLiteral("Razonando") : lines.last().trimmed();
            const QString preview = lastLine.length() > 80 ? lastLine.left(80) : lastLine;

            const QString thinkingBubble = QStringLiteral("Agente: %1...").arg(preview);
            if (!m_chatMessages.isEmpty() && m_chatMessages.last().startsWith("Agente: ") &&
                m_chatMessages.last().endsWith("...")) {
                m_chatMessages.last() = thinkingBubble;
            } else {
                m_chatMessages.append(thinkingBubble);
            }
            emit chatMessagesChanged();
            return;
        }

        removeTemporaryStatusBubble();

        const QString liveBubble = QStringLiteral("Agente: ") + partialContent;
        if (!m_chatMessages.isEmpty() && m_chatMessages.last().startsWith("Agente: ") &&
            !m_chatMessages.last().endsWith("...")) {
            m_chatMessages.last() = liveBubble;
        } else {
            m_chatMessages.append(liveBubble);
        }
        emit chatMessagesChanged();
    });

    connect(m_agentEngine, &AgentEngine::messageReceived, this, [this](const QString &response) {
        m_isGenerating = false;
        emit isGeneratingChanged();
        removeTemporaryStatusBubble();

        const QString finalBubble = QStringLiteral("Agente: ") + response;
        if (!m_chatMessages.isEmpty() && m_chatMessages.last().startsWith("Agente: ") &&
            !m_chatMessages.last().endsWith("...")) {
            m_chatMessages.last() = finalBubble;
        } else {
            m_chatMessages.append(finalBubble);
        }
        emit chatMessagesChanged();
    });

    connect(m_agentEngine, &AgentEngine::errorOccurred, this, [this](const QString &error) {
        m_isGenerating = false;
        emit isGeneratingChanged();
        removeTemporaryStatusBubble();
        m_chatMessages.append("Sistema: Error - " + error);
        emit chatMessagesChanged();
    });

    connect(m_agentEngine, &AgentEngine::finishedGenerating, this, [this]() {
        if (m_isGenerating) {
            m_isGenerating = false;
            emit isGeneratingChanged();
            removeTemporaryStatusBubble();
            emit chatMessagesChanged();
        }
    });

    connect(m_agentEngine, &AgentEngine::tokensUpdated, this, [this](int prompt, int completion, int total) {
        Q_UNUSED(prompt);
        Q_UNUSED(completion);
        m_usedTokens = total;
        emit tokensChanged();
    });
}

void ChatViewModel::removeTemporaryStatusBubble() {
    while (!m_chatMessages.isEmpty()) {
        const QString &lastMsg = m_chatMessages.last();
        if (lastMsg.startsWith("Agente: ") && lastMsg.endsWith("...")) {
            m_chatMessages.removeLast();
        } else {
            break;
        }
    }
}

void ChatViewModel::setWorkspacePath(const QString &path) {
    const QString cleanPath = ChatUiHelper::normalizeFilePath(path);
    if (cleanPath.isEmpty() || cleanPath == m_agentEngine->workspaceDir()) return;

    m_agentEngine->setWorkspaceDir(cleanPath);
    QSettings settings("FronterMind", "Harness");
    settings.setValue("workspacePath", cleanPath);
    emit workspacePathChanged();
}

void ChatViewModel::attachFile(const QString &path) {
    const QString clean = ChatUiHelper::normalizeFilePath(path);
    QFile file(clean);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_attachedFileName = QFileInfo(clean).fileName();
        m_attachedFileContent = QString::fromUtf8(file.readAll());
        emit attachmentChanged();
    } else {
        appendSystemMessage("No se pudo leer el archivo adjunto.");
    }
}

void ChatViewModel::clearAttachment() {
    m_attachedFileName.clear();
    m_attachedFileContent.clear();
    emit attachmentChanged();
}

void ChatViewModel::sendMessage(const QString &text) {
    if ((text.trimmed().isEmpty() && m_attachedFileName.isEmpty()) || m_isGenerating) return;

    const QString activeModel = m_engineVM ? m_engineVM->currentModel() : QStringLiteral("Ninguno");
    if (activeModel == "Ninguno" && m_engineVM && m_engineVM->currentEngine() == "llama.cpp") {
        appendSystemMessage("Selecciona o registra un modelo primero.");
        return;
    }

    QString finalMessage = text;
    if (!m_attachedFileContent.isEmpty()) {
        finalMessage = QStringLiteral("Contenido del archivo '%1':\n\n```\n%2\n```\n\n%3")
                           .arg(m_attachedFileName, m_attachedFileContent, text);
        m_chatMessages.append("Tú: [Archivo: " + m_attachedFileName + "] " + text);
        clearAttachment();
    } else {
        m_chatMessages.append("Tú: " + text);
    }

    emit chatMessagesChanged();
    m_agentEngine->sendMessage(activeModel, finalMessage);
}

void ChatViewModel::stopGeneration() {
    m_agentEngine->stopGeneration();
}

void ChatViewModel::clearChat() {
    m_agentEngine->stopGeneration();
    m_chatMessages.clear();
    m_agentEngine->clearMemory();
    m_usedTokens = 0;
    emit chatMessagesChanged();
    emit tokensChanged();
}

void ChatViewModel::appendSystemMessage(const QString &msg) {
    m_chatMessages.append("Sistema: " + msg);
    emit chatMessagesChanged();
}
