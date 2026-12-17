// ============================================================================
// ARCHIVO: src/core/agent/AgentEngine.cpp
// ============================================================================
#include "AgentEngine.h"
#include "tools/FileSystemTools.h"
#include "tools/TerminalTool.h"
#include "tools/WebTools.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QRegularExpression>
#include <QDir>
#include <QUrl>
#include <QDate>

// ============================================================================
// SECCIÓN 1: INICIALIZACIÓN DEL MOTOR Y REGISTRO DE HERRAMIENTAS C++
// ============================================================================
AgentEngine::AgentEngine(QObject *parent)
    : QObject(parent)
    , m_networkManager(new QNetworkAccessManager(this))
    , m_memory(4096)
    , m_workspaceDir(QDir::currentPath())
{
    registerFileSystemTools(m_toolRegistry);
    registerTerminalTools(m_toolRegistry);
    registerWebTools(m_toolRegistry);
    updateSystemPromptWithWorkspace();
}

void AgentEngine::setWorkspaceDir(const QString &dirPath) {
    QDir dir(dirPath);
    if (!dir.exists()) return;
    m_workspaceDir = dir.absolutePath();
    QDir::setCurrent(m_workspaceDir);
    updateSystemPromptWithWorkspace();
}

// ============================================================================
// SECCIÓN 2: SYSTEM PROMPT LIMPIO Y NEUTRAL (SIN CONTAMINACIÓN DE EJEMPLOS)
// ============================================================================
void AgentEngine::updateSystemPromptWithWorkspace() {
    const QString today = QDate::currentDate().toString(Qt::ISODate);

    m_memory.setSystemPrompt(QStringLiteral(
        "Eres FronterMind, un asistente de ingeniería de software e inteligencia artificial ejecutándose localmente. "
        "Fecha actual: %1. Directorio del proyecto (Workspace): '%2'. "
        "Responde siempre de forma natural, directa y precisa. "
        "Usa la herramienta de búsqueda web siempre que el usuario pregunte por eventos recientes, lanzamientos, "
        "noticias o datos actualizados que no conozcas con certeza. "
        "Usa las herramientas de archivos o terminal cuando el usuario pida inspeccionar o modificar el proyecto. "
        "Si el usuario solo saluda o conversa, responde normalmente sin invocar herramientas."
        "No crees ni modifiques archivos en disco a menos que el usuario pida explícitamente guardar o editar un archivo. "
        "Si el usuario pide una tabla, resumen, código o explicación, respóndelo directamente en el chat."
    )
        .arg(today, m_workspaceDir));
}

// ============================================================================
// SECCIÓN 3: PARSER AUXILIAR DE TOOL CALLS EN TEXTO Y LIMPIEZA DE <think>
// ============================================================================
QList<ToolCallData> AgentEngine::extractXmlToolCalls(QString &contentInOut) {
    QList<ToolCallData> calls;

    static const QRegularExpression toolBlockRegex(
        R"((?:<tool_call>|```(?:xml|json|tool_call)?)\s*(\{\s*"name"\s*:\s*"[^"]+"\s*,\s*"arguments"\s*:\s*\{[\s\S]*?\}\s*\})\s*(?:</tool_call>|```))",
        QRegularExpression::CaseInsensitiveOption
    );

    auto it = toolBlockRegex.globalMatch(contentInOut);
    int idx = 1;
    int firstMatchPos = -1;

    while (it.hasNext()) {
        auto match = it.next();
        if (firstMatchPos == -1) {
            firstMatchPos = match.capturedStart();
        }

        QJsonParseError err;
        const QJsonDocument doc = QJsonDocument::fromJson(match.captured(1).toUtf8(), &err);
        if (err.error == QJsonParseError::NoError && doc.isObject()) {
            const QJsonObject obj = doc.object();
            const QString fnName = obj["name"].toString().trimmed();
            if (!fnName.isEmpty()) {
                ToolCallData call;
                call.id = QStringLiteral("call_text_%1").arg(idx++);
                call.name = fnName;
                if (obj["arguments"].isObject()) {
                    call.argumentsJson = QString::fromUtf8(
                        QJsonDocument(obj["arguments"].toObject()).toJson(QJsonDocument::Compact)
                    );
                } else if (obj["arguments"].isString()) {
                    call.argumentsJson = obj["arguments"].toString();
                } else {
                    call.argumentsJson = QStringLiteral("{}");
                }
                calls.append(call);
            }
        }
    }

    if (!calls.isEmpty() && firstMatchPos != -1) {
        contentInOut = contentInOut.left(firstMatchPos).trimmed();
    }

    return calls;
}

QString AgentEngine::summarizeToolArgs(const QString &toolName, const QString &argsJson) {
    Q_UNUSED(toolName);
    const QJsonObject obj = QJsonDocument::fromJson(argsJson.toUtf8()).object();
    if (obj.contains("path"))    return obj["path"].toString();
    if (obj.contains("command")) return obj["command"].toString();
    if (obj.contains("query"))   return obj["query"].toString();
    if (obj.contains("url"))     return obj["url"].toString();
    return argsJson.simplified().left(80);
}

QString AgentEngine::stripThinkingBlocks(const QString &text) {
    QString cleaned = text;
    static const QRegularExpression thinkRegex(
        R"(<think>[\s\S]*?</think>\s*)",
        QRegularExpression::CaseInsensitiveOption
    );
    cleaned.remove(thinkRegex);
    return cleaned.trimmed();
}

// ============================================================================
// SECCIÓN 4: GESTIÓN DE MEMORIA, MCP Y CANCELACIÓN DE GENERACIÓN
// ============================================================================
void AgentEngine::clearMemory() {
    stopGeneration();
    m_memory.clear();
    emit tokensUpdated(0, 0, 0);
}

void AgentEngine::setMaxContextTokens(int maxTokens) {
    m_memory.setMaxContextTokens(maxTokens);
}

void AgentEngine::setSystemPrompt(const QString &prompt) {
    m_memory.setSystemPrompt(prompt);
}

bool AgentEngine::addMcpServer(const QString &name, const QString &command, const QStringList &args, QString &errorOut) {
    auto *client = new McpClient(name, this);
    if (!client->connectToServer(command, args, errorOut)) {
        delete client;
        return false;
    }
    for (const McpToolInfo &info : client->discoveredTools()) {
        m_toolRegistry.registerTool(std::make_unique<McpBridgeTool>(client, info));
    }
    m_mcpClients.append(client);
    return true;
}

// ============================================================================
// SECCIÓN 4.1: CANCELACIÓN SEGURA DE GENERACIÓN (SIN DEREFERENCE DE NULLPTR)
// ============================================================================
void AgentEngine::stopGeneration() {
    if (m_activeReply) {
        QNetworkReply *reply = m_activeReply.data();
        m_activeReply = nullptr; // Limpiar ANTES de abort() para evitar re-entrada nula
        reply->disconnect(this); // Evitar que finished/readyRead disparen lógica duplicada
        reply->abort();
        reply->deleteLater();
    }
    emit finishedGenerating();
}

// ============================================================================
// SECCIÓN 5: ENTRADA DE MENSAJE Y SONDEO AGNÓSTICO DE CAPACIDADES (/props)
// ============================================================================
void AgentEngine::sendMessage(const QString &modelName, const QString &text) {
    if (!modelName.trimmed().isEmpty()) {
        m_activeModel = modelName.trimmed();
    }
    if (text.trimmed().isEmpty()) return;

    emit startedGenerating();
    m_memory.addUserMessage(text);
    emit tokensUpdated(m_memory.usedTokens(), 0, m_memory.usedTokens());

    if (!m_toolsCapabilityProbed) {
        probeServerCapabilitiesAndRun(8);
    } else {
        performInferenceStep(8);
    }
}

void AgentEngine::probeServerCapabilitiesAndRun(int remainingSteps) {
    QUrl propsUrl(m_serverUrl);
    propsUrl.setPath(QStringLiteral("/props"));

    QNetworkRequest req(propsUrl);
    req.setTransferTimeout(1500);

    QNetworkReply *reply = m_networkManager->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, remainingSteps]() {
        reply->deleteLater();
        m_toolsCapabilityProbed = true;
        m_modelSupportsTools = true; // Optimista por defecto para backends sin /props (Ollama / LM Studio)

        if (reply->error() == QNetworkReply::NoError) {
            const QJsonObject obj = QJsonDocument::fromJson(reply->readAll()).object();

            // 1. Estándar moderno de llama-server: chat_template_caps.supports_tools
            if (obj.contains("chat_template_caps") && obj["chat_template_caps"].isObject()) {
                const QJsonObject caps = obj["chat_template_caps"].toObject();
                if (caps.contains("supports_tools")) {
                    m_modelSupportsTools = caps["supports_tools"].toBool(false);
                }
            }
            // 2. Fallback: revisar si la plantilla Jinja del GGUF menciona "tools"
            else if (obj.contains("chat_template") && obj["chat_template"].isString()) {
                const QString tpl = obj["chat_template"].toString();
                m_modelSupportsTools = tpl.contains("tools", Qt::CaseSensitive);
            }
        }

        performInferenceStep(remainingSteps);
    });
}

// ============================================================================
// SECCIÓN 6: BUCLE DE INFERENCIA CON STREAMING SSE Y FALLBACK AUTOMÁTICO
// ============================================================================
void AgentEngine::performInferenceStep(int remainingSteps) {
    if (remainingSteps <= 0) {
        emit errorOccurred(QStringLiteral("Se alcanzó el límite máximo de pasos de herramientas por turno."));
        emit finishedGenerating();
        return;
    }

    QUrl url(m_serverUrl);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));

    if (!m_apiKey.isEmpty()) {
        request.setRawHeader("Authorization", QByteArray("Bearer ") + m_apiKey.toUtf8());
    }

    QJsonObject rootObj;
    rootObj["model"] = m_activeModel;
    rootObj["messages"] = m_memory.buildApiMessagesPayload();
    rootObj["temperature"] = m_temperature;
    rootObj["top_p"] = m_topP;
    rootObj["max_tokens"] = 1536;
    rootObj["repeat_penalty"] = 1.12;
    rootObj["stream"] = true;

    if (!m_toolRegistry.isEmpty() && m_modelSupportsTools) {
        rootObj["tools"] = m_toolRegistry.buildToolsJson();
        rootObj["tool_choice"] = QStringLiteral("auto");
    }

    m_sseBuffer.clear();
    m_streamedContent.clear();
    m_streamedToolCalls = QJsonArray();

    QJsonDocument doc(rootObj);
    QNetworkReply *reply = m_networkManager->post(request, doc.toJson(QJsonDocument::Compact));
    m_activeReply = reply;

    // --- 6.1: Lectura en tiempo real de Server-Sent Events (SSE) ---
    connect(reply, &QNetworkReply::readyRead, this, [this, reply]() {
        if (m_activeReply != reply) return;
        m_sseBuffer.append(reply->readAll());

        int newlineIdx;
        while ((newlineIdx = m_sseBuffer.indexOf('\n')) != -1) {
            QByteArray line = m_sseBuffer.left(newlineIdx).trimmed();
            m_sseBuffer.remove(0, newlineIdx + 1);

            if (line.isEmpty() || !line.startsWith("data:")) continue;
            QByteArray dataPayload = line.mid(5).trimmed();
            if (dataPayload == "[DONE]") continue;

            QJsonParseError parseErr;
            const QJsonDocument chunkDoc = QJsonDocument::fromJson(dataPayload, &parseErr);
            if (parseErr.error != QJsonParseError::NoError || !chunkDoc.isObject()) continue;

            const QJsonObject chunkObj = chunkDoc.object();

            if (chunkObj.contains("usage") && chunkObj["usage"].isObject()) {
                const QJsonObject usage = chunkObj["usage"].toObject();
                const int promptTok = usage["prompt_tokens"].toInt();
                const int compTok   = usage["completion_tokens"].toInt();
                const int totalTok  = usage["total_tokens"].toInt();
                if (totalTok > 0) {
                    m_memory.updateActualTokenUsage(promptTok, compTok);
                    emit tokensUpdated(promptTok, compTok, totalTok);
                }
            }

            const QJsonArray choices = chunkObj["choices"].toArray();
            if (choices.isEmpty()) continue;

            const QJsonObject choice = choices[0].toObject();
            const QJsonObject delta = choice["delta"].toObject();

            const QString reasoningDelta = delta["reasoning_content"].toString();
            const QString contentDelta   = delta["content"].toString();

            if (!reasoningDelta.isEmpty()) {
                if (!m_streamedContent.startsWith("<think>")) {
                    m_streamedContent.prepend("<think>");
                }
                m_streamedContent += reasoningDelta;
            }
            if (!contentDelta.isEmpty()) {
                if (m_streamedContent.startsWith("<think>") && !m_streamedContent.contains("</think>")) {
                    m_streamedContent += "</think>\n\n";
                }
                m_streamedContent += contentDelta;
            }

            // Acumular fragmentos de tool_calls nativos de OpenAI en streaming
            if (delta.contains("tool_calls") && delta["tool_calls"].isArray()) {
                for (const QJsonValue &tcVal : delta["tool_calls"].toArray()) {
                    const QJsonObject tcDelta = tcVal.toObject();
                    const int index = tcDelta["index"].toInt(0);

                    while (m_streamedToolCalls.size() <= index) {
                        QJsonObject emptyTc;
                        emptyTc["id"] = QStringLiteral("call_%1").arg(m_streamedToolCalls.size() + 1);
                        emptyTc["type"] = QStringLiteral("function");
                        emptyTc["function"] = QJsonObject{{"name", ""}, {"arguments", ""}};
                        m_streamedToolCalls.append(emptyTc);
                    }

                    QJsonObject currentTc = m_streamedToolCalls[index].toObject();
                    if (tcDelta.contains("id") && !tcDelta["id"].toString().isEmpty()) {
                        currentTc["id"] = tcDelta["id"].toString();
                    }
                    if (tcDelta.contains("function") && tcDelta["function"].isObject()) {
                        const QJsonObject fnDelta = tcDelta["function"].toObject();
                        QJsonObject currentFn = currentTc["function"].toObject();
                        if (fnDelta.contains("name")) {
                            currentFn["name"] = currentFn["name"].toString() + fnDelta["name"].toString();
                        }
                        if (fnDelta.contains("arguments")) {
                            currentFn["arguments"] = currentFn["arguments"].toString() + fnDelta["arguments"].toString();
                        }
                        currentTc["function"] = currentFn;
                    }
                    m_streamedToolCalls[index] = currentTc;
                }
            }

            if (m_streamedToolCalls.isEmpty() && !m_streamedContent.isEmpty() && !m_streamedContent.contains("<tool_call>")) {
                emit streamChunkReceived(m_streamedContent);
            }
        }
    });

    // --- 6.2: Cierre del Stream SSE, Fallback HTTP y Ejecución de Herramientas ---
    connect(reply, &QNetworkReply::finished, this, [this, reply, remainingSteps]() {
        if (m_activeReply == reply) {
            m_activeReply = nullptr;
        }
        reply->deleteLater();

        if (reply->error() == QNetworkReply::OperationCanceledError) {
            emit finishedGenerating();
            return;
        }

        if (reply->error() != QNetworkReply::NoError) {
            const int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            // Fallback automático: si el servidor rechazó el payload con tools (400/500),
            // desactivar tools para este modelo y reintentar limpiamente una sola vez.
            if (m_modelSupportsTools && !m_toolRegistry.isEmpty() && (statusCode == 400 || statusCode == 500)) {
                m_modelSupportsTools = false;
                performInferenceStep(remainingSteps);
                return;
            }

            emit errorOccurred(reply->errorString());
            emit finishedGenerating();
            return;
        }

        // Fallback para servidores que devuelven JSON completo sin formato SSE
        if (m_streamedContent.isEmpty() && m_streamedToolCalls.isEmpty() && !m_sseBuffer.trimmed().isEmpty()) {
            const QJsonDocument fullDoc = QJsonDocument::fromJson(m_sseBuffer);
            if (fullDoc.isObject()) {
                const QJsonObject jsonObj = fullDoc.object();
                if (jsonObj.contains("usage")) {
                    const QJsonObject usage = jsonObj["usage"].toObject();
                    m_memory.updateActualTokenUsage(usage["prompt_tokens"].toInt(), usage["completion_tokens"].toInt());
                    emit tokensUpdated(usage["prompt_tokens"].toInt(), usage["completion_tokens"].toInt(), usage["total_tokens"].toInt());
                }
                const QJsonArray choices = jsonObj["choices"].toArray();
                if (!choices.isEmpty()) {
                    const QJsonObject msg = choices[0].toObject()["message"].toObject();
                    m_streamedContent = msg["content"].toString();
                    if (m_streamedContent.isEmpty() && msg.contains("reasoning_content")) {
                        m_streamedContent = msg["reasoning_content"].toString();
                    }
                    if (msg.contains("tool_calls") && msg["tool_calls"].isArray()) {
                        m_streamedToolCalls = msg["tool_calls"].toArray();
                    }
                }
            }
        }

        // 1. Recolectar tool_calls nativos de OpenAI
        QList<ToolCallData> parsedCalls;
        for (const QJsonValue &tcVal : m_streamedToolCalls) {
            const QJsonObject tcObj = tcVal.toObject();
            const QJsonObject fnObj = tcObj["function"].toObject();
            const QString fnName = fnObj["name"].toString().trimmed();
            if (fnName.isEmpty()) continue;

            ToolCallData call;
            call.id = tcObj["id"].toString(QStringLiteral("call_1"));
            call.name = fnName;
            if (fnObj["arguments"].isString()) {
                call.argumentsJson = fnObj["arguments"].toString();
            } else if (fnObj["arguments"].isObject()) {
                call.argumentsJson = QString::fromUtf8(
                    QJsonDocument(fnObj["arguments"].toObject()).toJson(QJsonDocument::Compact)
                );
            }
            parsedCalls.append(call);
        }

        // 2. Fallback para bloques <tool_call> o JSON de herramienta en texto
        if (parsedCalls.isEmpty() && m_streamedContent.contains("\"arguments\"")) {
            parsedCalls = extractXmlToolCalls(m_streamedContent);
        }

        // 3. Ejecutar herramientas solicitadas y continuar el turno agéntico
        if (!parsedCalls.isEmpty()) {
            m_memory.addAssistantMessage(stripThinkingBlocks(m_streamedContent), parsedCalls);

            for (const ToolCallData &call : parsedCalls) {
                const QString targetSummary = summarizeToolArgs(call.name, call.argumentsJson);
                const ToolResult res = m_toolRegistry.executeTool(call.name, call.argumentsJson);

                const QString firstLinePreview = res.output.section('\n', 0, 0).trimmed().left(90);
                emit toolActionLogged(call.name, targetSummary, firstLinePreview, res.isError);

                m_memory.addToolResultMessage(call.id, call.name, res.output);
            }

            performInferenceStep(remainingSteps - 1);
            return;
        }

        // 4. Respuesta final de texto completada
        if (m_streamedContent.trimmed().isEmpty()) {
            emit errorOccurred(QStringLiteral("El modelo devolvió una respuesta vacía."));
        } else {
            const QString cleanForMemory = stripThinkingBlocks(m_streamedContent);
            m_memory.addAssistantMessage(cleanForMemory.isEmpty() ? m_streamedContent : cleanForMemory);
            emit messageReceived(m_streamedContent);
        }

        emit finishedGenerating();
    });
}
