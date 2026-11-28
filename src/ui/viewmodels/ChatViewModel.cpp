// ============================================================================
// ARCHIVO: src/ui/viewmodels/ChatViewModel.cpp
// ============================================================================
#include "ChatViewModel.h"
#include "ChatUiHelper.h"

#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QGuiApplication>
#include <QClipboard>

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

    loadChatHistory();

    connect(m_agentEngine, &AgentEngine::startedGenerating, this, [this]() {
        m_isGenerating = true;
        emit isGeneratingChanged();
        m_messageModel.append("Agente: Analizando solicitud y planificando pasos...");
        emit chatMessagesChanged();
    });

    connect(m_agentEngine, &AgentEngine::toolActionLogged, this,
            [this](const QString &toolName, const QString &targetSummary, const QString &resultPreview, bool isError) {
        Q_UNUSED(resultPreview);
        const QString stepLine = "Tool: " + ChatUiHelper::formatNaturalToolStatus(toolName, targetSummary, isError);
        const QString nextThought = ChatUiHelper::nextMonologueForTool(toolName, targetSummary);

        if (!m_messageModel.isEmpty() && m_messageModel.last().startsWith("Agente: ")) {
            const int lastIdx = m_messageModel.size() - 1;
            m_messageModel.insertAt(lastIdx, stepLine);
            m_messageModel.updateLast(nextThought);
        } else {
            m_messageModel.append(stepLine);
            m_messageModel.append(nextThought);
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
            if (!m_messageModel.isEmpty() && m_messageModel.last().startsWith("Agente: ") &&
                m_messageModel.last().endsWith("...")) {
                m_messageModel.updateLast(thinkingBubble);
            } else {
                m_messageModel.append(thinkingBubble);
            }
            return;
        }

        removeTemporaryStatusBubble();

        const QString liveBubble = QStringLiteral("Agente: ") + partialContent;
        if (!m_messageModel.isEmpty() && m_messageModel.last().startsWith("Agente: ") &&
            !m_messageModel.last().endsWith("...")) {
            m_messageModel.updateLast(liveBubble);
        } else {
            m_messageModel.append(liveBubble);
        }
    });

    connect(m_agentEngine, &AgentEngine::messageReceived, this, [this](const QString &response) {
        m_isGenerating = false;
        emit isGeneratingChanged();
        removeTemporaryStatusBubble();

        const QString finalBubble = QStringLiteral("Agente: ") + response;
        if (!m_messageModel.isEmpty() && m_messageModel.last().startsWith("Agente: ") &&
            !m_messageModel.last().endsWith("...")) {
            m_messageModel.updateLast(finalBubble);
        } else {
            m_messageModel.append(finalBubble);
        }
        emit chatMessagesChanged();
        saveChatHistory();
    });

    connect(m_agentEngine, &AgentEngine::errorOccurred, this, [this](const QString &error) {
        m_isGenerating = false;
        emit isGeneratingChanged();
        removeTemporaryStatusBubble();
        m_messageModel.append("Sistema: Error - " + error);
        emit chatMessagesChanged();
    });

    connect(m_agentEngine, &AgentEngine::finishedGenerating, this, [this]() {
        if (m_isGenerating) {
            m_isGenerating = false;
            emit isGeneratingChanged();
            removeTemporaryStatusBubble();
            emit chatMessagesChanged();
            saveChatHistory();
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
    while (!m_messageModel.isEmpty()) {
        const QString &lastMsg = m_messageModel.last();
        if (lastMsg.startsWith("Agente: ") && lastMsg.endsWith("...")) {
            m_messageModel.removeLast();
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
        m_messageModel.append("Tú: [Archivo: " + m_attachedFileName + "] " + text);
        clearAttachment();
    } else {
        m_messageModel.append("Tú: " + text);
    }

    m_lastUserPrompt = finalMessage;
    emit chatMessagesChanged();
    saveChatHistory();
    m_agentEngine->sendMessage(activeModel, finalMessage);
}

void ChatViewModel::regenerateLastResponse() {
    if (m_isGenerating || m_messageModel.isEmpty()) return;

    while (!m_messageModel.isEmpty() && !m_messageModel.last().startsWith("Tú:")) {
        m_messageModel.removeLast();
    }

    if (m_lastUserPrompt.isEmpty() && !m_messageModel.isEmpty() && m_messageModel.last().startsWith("Tú: ")) {
        m_lastUserPrompt = m_messageModel.last().mid(4).trimmed();
    }

    if (m_lastUserPrompt.isEmpty()) return;

    emit chatMessagesChanged();
    const QString activeModel = m_engineVM ? m_engineVM->currentModel() : QStringLiteral("local");
    m_agentEngine->sendMessage(activeModel, m_lastUserPrompt);
}

void ChatViewModel::copyMessageToClipboard(const QString &rawMessage) const {
    if (QClipboard *cb = QGuiApplication::clipboard()) {
        QString clean = rawMessage;
        if (clean.startsWith("Agente: ")) clean.remove(0, 8);
        else if (clean.startsWith("Tú: ")) clean.remove(0, 4);
        cb->setText(clean.trimmed());
    }
}

void ChatViewModel::stopGeneration() {
    m_agentEngine->stopGeneration();
}

void ChatViewModel::clearChat() {
    m_agentEngine->stopGeneration();
    m_messageModel.clear();
    m_lastUserPrompt.clear();
    m_agentEngine->clearMemory();
    m_usedTokens = 0;
    saveChatHistory();
    emit chatMessagesChanged();
    emit tokensChanged();
}

void ChatViewModel::appendSystemMessage(const QString &msg) {
    m_messageModel.append("Sistema: " + msg);
    emit chatMessagesChanged();
}

void ChatViewModel::saveChatHistory() const {
    QSettings settings("FronterMind", "Harness");
    settings.setValue("chat/sessionMessages", m_messageModel.toStringList());
    settings.setValue("chat/lastUserPrompt", m_lastUserPrompt);
}

void ChatViewModel::loadChatHistory() {
    QSettings settings("FronterMind", "Harness");
    m_messageModel.setAll(settings.value("chat/sessionMessages").toStringList());
    m_lastUserPrompt = settings.value("chat/lastUserPrompt").toString();
}
