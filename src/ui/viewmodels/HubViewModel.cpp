#include "HubViewModel.h"
#include <QRegularExpression>
#include <QVariantMap>

HubViewModel::HubViewModel(QObject *parent)
    : QObject(parent), m_service(new fm::hub::HfHubService(this)) {
    m_debounceTimer.setSingleShot(true);
    m_debounceTimer.setInterval(220);

    connect(&m_debounceTimer, &QTimer::timeout, this, [this]() {
        m_isSearching = true;
        emit isSearchingChanged();
        m_service->searchModels(m_pendingQuery, 30);
    });

    connect(m_service, &fm::hub::HfHubService::searchResultsReady, this,
            [this](const QList<fm::hub::HfModelSummary> &results, bool fromCache) {
                QVariantList list;
                list.reserve(results.size());
                for (const auto &m : results) {
                    QVariantMap row;
                    row.insert(QStringLiteral("id"), m.id);
                    row.insert(QStringLiteral("author"), m.author);
                    row.insert(QStringLiteral("name"), m.name);
                    row.insert(QStringLiteral("tagsText"), m.tags.join(QStringLiteral("  •  ")));
                    row.insert(QStringLiteral("downloads"), m.downloads);
                    row.insert(QStringLiteral("likes"), m.likes);
                    list.append(row);
                }
                m_searchResults = list;
                emit searchResultsChanged();

                if (!fromCache) {
                    m_isSearching = false;
                    emit isSearchingChanged();
                }
            });

    connect(m_service, &fm::hub::HfHubService::modelDetailReady, this,
            [this](const fm::hub::HfModelDetail &detail) {
                m_selectedModelId = detail.id;
                m_selectedReadme = detail.readmeMarkdown;
                m_readmeBlocks = parseMarkdownBlocks(detail.readmeMarkdown);

                QVariantList qlist;
                qlist.reserve(detail.quantFiles.size());
                for (const auto &q : detail.quantFiles) {
                    QVariantMap row;
                    row.insert(QStringLiteral("modelId"), q.modelId);
                    row.insert(QStringLiteral("filename"), q.filename);
                    row.insert(QStringLiteral("downloadUrl"), q.downloadUrl);
                    row.insert(QStringLiteral("quantTag"), q.quantTag);
                    row.insert(QStringLiteral("bitsLabel"), q.bitsLabel);
                    row.insert(QStringLiteral("sizeText"), formatBytes(q.sizeBytes));
                    row.insert(QStringLiteral("vramText"), formatBytes(q.estimatedVramBytes));
                    row.insert(QStringLiteral("isInstalled"), q.isInstalled);
                    row.insert(QStringLiteral("localPath"), q.localPath);
                    qlist.append(row);
                }
                m_quantFiles = qlist;
                m_isLoadingDetail = false;
                emit detailChanged();
                emit isLoadingDetailChanged();
            });

    connect(m_service, &fm::hub::HfHubService::downloadProgressChanged, this,
            [this](const fm::hub::DownloadProgress &p) {
                m_download = p;
                emit downloadChanged();
            });

    connect(m_service, &fm::hub::HfHubService::modelInstalled, this,
            [this](const QString &modelId, const QString &filename, const QString &localPath) {
                refreshInstalled();
                emit modelInstalled(modelId, filename, localPath);
                if (m_selectedModelId == modelId) selectModel(modelId);
            });

    connect(m_service, &fm::hub::HfHubService::modelUninstalled, this,
            [this](const QString &modelId, const QString &) {
                refreshInstalled();
                if (m_selectedModelId == modelId) selectModel(modelId);
            });

    connect(m_service, &fm::hub::HfHubService::errorOccurred, this,
            [this](const QString &msg) {
                m_isSearching = false;
                m_isLoadingDetail = false;
                emit isSearchingChanged();
                emit isLoadingDetailChanged();
                emit errorOccurred(msg);
            });

    refreshInstalled();
}

double HubViewModel::downloadProgress() const {
    if (m_download.bytesTotal <= 0) return 0.0;
    return static_cast<double>(m_download.bytesReceived) / static_cast<double>(m_download.bytesTotal);
}

QString HubViewModel::downloadSpeedText() const {
    if (m_download.speedBytesPerSec <= 0.0) return QStringLiteral("0 B/s");
    return formatBytes(static_cast<qint64>(m_download.speedBytesPerSec)) + QStringLiteral("/s");
}

QString HubViewModel::downloadEtaText() const {
    return formatEta(m_download.etaSeconds);
}

QString HubViewModel::downloadSizeText() const {
    return formatBytes(m_download.bytesReceived) + QStringLiteral(" / ") + formatBytes(m_download.bytesTotal);
}

void HubViewModel::setSearchQuery(const QString &query) {
    m_pendingQuery = query;
    m_debounceTimer.start();
}

void HubViewModel::selectModel(const QString &modelId) {
    if (modelId.isEmpty()) return;
    m_selectedModelId = modelId;
    m_isLoadingDetail = true;
    emit detailChanged();
    emit isLoadingDetailChanged();
    m_service->fetchModelDetail(modelId);
}

void HubViewModel::clearSelection() {
    m_selectedModelId.clear();
    m_selectedReadme.clear();
    m_readmeBlocks.clear();
    m_quantFiles.clear();
    m_isLoadingDetail = false;
    emit detailChanged();
    emit isLoadingDetailChanged();
}

void HubViewModel::refreshInstalled() {
    const auto list = m_service->listInstalledModels();
    QVariantList out;
    out.reserve(list.size());
    for (const auto &q : list) {
        QVariantMap row;
        row.insert(QStringLiteral("modelId"), q.modelId);
        row.insert(QStringLiteral("filename"), q.filename);
        row.insert(QStringLiteral("quantTag"), q.quantTag);
        row.insert(QStringLiteral("bitsLabel"), q.bitsLabel);
        row.insert(QStringLiteral("sizeText"), formatBytes(q.sizeBytes));
        row.insert(QStringLiteral("vramText"), formatBytes(q.estimatedVramBytes));
        row.insert(QStringLiteral("localPath"), q.localPath);
        out.append(row);
    }
    m_installedModels = out;
    emit installedModelsChanged();
}

void HubViewModel::downloadQuant(const QString &modelId, const QString &filename, const QString &url) {
    m_service->startDownload(modelId, filename, url);
}

void HubViewModel::cancelDownload() {
    m_service->cancelDownload();
}

void HubViewModel::uninstallQuant(const QString &modelId, const QString &filename) {
    m_service->uninstallModel(modelId, filename);
}

QString HubViewModel::formatBytes(qint64 bytes) {
    if (bytes <= 0) return QStringLiteral("0 B");
    constexpr double kb = 1024.0;
    constexpr double mb = kb * 1024.0;
    constexpr double gb = mb * 1024.0;
    if (bytes >= gb) return QString::number(bytes / gb, 102, 2) + QStringLiteral(" GB");
    if (bytes >= mb) return QString::number(bytes / mb, 102, 1) + QStringLiteral(" MB");
    if (bytes >= kb) return QString::number(bytes / kb, 102, 1) + QStringLiteral(" KB");
    return QString::number(bytes) + QStringLiteral(" B");
}

QString HubViewModel::formatEta(qint64 seconds) {
    if (seconds < 0) return QStringLiteral("--");
    if (seconds < 60) return QString::number(seconds) + QStringLiteral(" s");
    const qint64 mins = seconds / 60;
    const qint64 secs = seconds % 60;
    if (mins < 60) return QString::number(mins) + QStringLiteral("m ") + QString::number(secs) + QStringLiteral("s");
    const qint64 hrs = mins / 60;
    return QString::number(hrs) + QStringLiteral("h ") + QString::number(mins % 60) + QStringLiteral("m");
}

QString HubViewModel::renderMarkdownHtml(const QString &md) {
    return md;
}

QVariantList HubViewModel::parseMarkdownBlocks(const QString &md) {
    QVariantList blocks;
    const QStringList lines = md.split(QLatin1Char(10));

    bool inCode = false;
    bool inUl = false;
    bool inOl = false;
    bool inMdTable = false;
    bool inHtmlTable = false;
    bool inHtmlList = false;
    bool tableHeaderDone = false;
    QString codeLang;
    QStringList codeBuf;
    QString htmlBuf;

    auto closeLists = [&]() {
        if (inUl) { htmlBuf += QStringLiteral("</ul>"); inUl = false; }
        if (inOl) { htmlBuf += QStringLiteral("</ol>"); inOl = false; }
    };

    auto flushHtml = [&]() {
        closeLists();
        if (inMdTable) { htmlBuf += QStringLiteral("</table>"); inMdTable = false; tableHeaderDone = false; }
        const QString trimmedHtml = htmlBuf.trimmed();
        if (!trimmedHtml.isEmpty()) {
            QVariantMap b;
            b.insert(QStringLiteral("type"), QStringLiteral("html"));
            b.insert(QStringLiteral("content"), trimmedHtml);
            blocks.append(b);
        }
        htmlBuf.clear();
    };

    auto closeMdTable = [&]() {
        if (inMdTable) { htmlBuf += QStringLiteral("</table>"); inMdTable = false; tableHeaderDone = false; flushHtml(); }
    };

    auto dedentCode = [](const QStringList &rawLines) -> QString {
        int minIndent = INT_MAX;
        for (const QString &l : rawLines) {
            if (l.trimmed().isEmpty()) continue;
            int spaces = 0;
            while (spaces < l.size() && l.at(spaces) == QLatin1Char(32)) ++spaces;
            if (spaces < minIndent) minIndent = spaces;
        }
        if (minIndent == INT_MAX || minIndent == 0) return rawLines.join(QLatin1Char(10));
        QStringList out;
        out.reserve(rawLines.size());
        for (const QString &l : rawLines) {
            out.append(l.size() >= minIndent ? l.mid(minIndent) : l.trimmed());
        }
        return out.join(QLatin1Char(10));
    };

    auto formatInline = [](QString s) -> QString {
        static const QRegularExpression stripTagsRe(
            QStringLiteral(R"(</?(?:img|picture|source|details|summary|div|center|style|script)[^>]*>)"),
            QRegularExpression::CaseInsensitiveOption);
        s.remove(stripTagsRe);

        static const QRegularExpression safeTagRe(
            QStringLiteral(R"(<(/?(?:b|strong|i|em|u|s|sub|sup|code|br|ul|ol|li|a|span|table|thead|tbody|tr|th|td)(?:\s+[^>]*)?)>)"),
            QRegularExpression::CaseInsensitiveOption);
        QStringList savedTags;
        QRegularExpressionMatchIterator it = safeTagRe.globalMatch(s);
        QString out;
        int lastPos = 0;
        while (it.hasNext()) {
            auto m = it.next();
            out += s.mid(lastPos, m.capturedStart() - lastPos);
            out += QStringLiteral("\x01TAG%1\x02").arg(savedTags.size());
            savedTags.append(m.captured(0));
            lastPos = m.capturedEnd();
        }
        out += s.mid(lastPos);

        static const QRegularExpression entityRe(QStringLiteral(R"(&(?:#\d+|#x[0-9a-fA-F]+|[a-zA-Z]+);)"));
        QStringList savedEntities;
        QRegularExpressionMatchIterator eit = entityRe.globalMatch(out);
        QString out2;
        lastPos = 0;
        while (eit.hasNext()) {
            auto m = eit.next();
            out2 += out.mid(lastPos, m.capturedStart() - lastPos);
            out2 += QStringLiteral("\x01ENT%1\x02").arg(savedEntities.size());
            savedEntities.append(m.captured(0));
            lastPos = m.capturedEnd();
        }
        out2 += out.mid(lastPos);

        s = out2.toHtmlEscaped();

        static const QRegularExpression codeRe(QStringLiteral(R"(`([^`]+)`)"));
        s.replace(codeRe, QStringLiteral(R"(<code style="background-color:#181825;color:#cba6f7;font-family:monospace;">\1</code>)"));
        static const QRegularExpression linkRe(QStringLiteral(R"(\[([^\]]+)\]\((https?://[^\)]+)\))"));
        s.replace(linkRe, QStringLiteral(R"(<a href="\2" style="color:#89b4fa;text-decoration:none;">\1</a>)"));
        static const QRegularExpression boldRe(QStringLiteral(R"(\*\*([^\*]+)\*\*)"));
        s.replace(boldRe, QStringLiteral(R"(<b>\1</b>)"));
        static const QRegularExpression italicRe(QStringLiteral(R"(\*([^\*]+)\*)"));
        s.replace(italicRe, QStringLiteral(R"(<i>\1</i>)"));

        for (int i = 0; i < savedTags.size(); ++i) {
            s.replace(QStringLiteral("\x01TAG%1\x02").arg(i), savedTags.at(i));
        }
        for (int i = 0; i < savedEntities.size(); ++i) {
            s.replace(QStringLiteral("\x01ENT%1\x02").arg(i), savedEntities.at(i));
        }
        return s;
    };

    static const QRegularExpression htmlTableOpenRe(QStringLiteral(R"(<table\b[^>]*>)"), QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression htmlTableCloseRe(QStringLiteral(R"(</table\s*>)"), QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression htmlListOpenRe(QStringLiteral(R"(<(?:ul|ol)\b[^>]*>)"), QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression htmlListCloseRe(QStringLiteral(R"(</(?:ul|ol)\s*>)"), QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression olItemRe(QStringLiteral(R"(^\d+\.\s+(.+)$)"));
    static const QRegularExpression gfmAlertRe(QStringLiteral(R"(^\[!(NOTE|TIP|IMPORTANT|WARNING|CAUTION)\]$)"), QRegularExpression::CaseInsensitiveOption);

    for (const QString &rawLine : lines) {
        const QString trimmed = rawLine.trimmed();

        // 1. Bloques de código cercados (```)
        if (trimmed.startsWith(QStringLiteral("```"))) {
            if (!inCode) {
                flushHtml();
                inCode = true;
                codeLang = trimmed.mid(3).trimmed();
                codeBuf.clear();
            } else {
                QVariantMap b;
                b.insert(QStringLiteral("type"), QStringLiteral("code"));
                b.insert(QStringLiteral("lang"), codeLang);
                b.insert(QStringLiteral("content"), dedentCode(codeBuf));
                blocks.append(b);
                inCode = false;
                codeLang.clear();
            }
            continue;
        }

        if (inCode) {
            codeBuf.append(rawLine);
            continue;
        }

        // 2. Tablas HTML completas (<table>...</table>) sin cortar ni envolver en <p>
        if (!inHtmlTable && htmlTableOpenRe.match(trimmed).hasMatch()) {
            flushHtml();
            inHtmlTable = true;
            QString styledLine = trimmed;
            styledLine.replace(htmlTableOpenRe, QStringLiteral(R"(<table width="100%" border="1" bordercolor="#313244" cellspacing="0" cellpadding="6" style="background-color:#181825;">)"));
            htmlBuf += formatInline(styledLine);
            if (htmlTableCloseRe.match(trimmed).hasMatch()) {
                inHtmlTable = false;
                flushHtml();
            }
            continue;
        }

        if (inHtmlTable) {
            if (!trimmed.isEmpty()) {
                QString cellLine = trimmed;
                static const QRegularExpression thOpenRe(QStringLiteral(R"(<th\b[^>]*>)"), QRegularExpression::CaseInsensitiveOption);
                cellLine.replace(thOpenRe, QStringLiteral(R"(<th align="left" style="background-color:#1e1e2e;color:#cba6f7;">)"));
                htmlBuf += formatInline(cellLine);
            }
            if (htmlTableCloseRe.match(trimmed).hasMatch()) {
                inHtmlTable = false;
                flushHtml();
            }
            continue;
        }

        // 3. Listas HTML crudas (<ul>...</ul> / <ol>...</ol>) sin envolver en <p>
        if (!inHtmlList && htmlListOpenRe.match(trimmed).hasMatch()) {
            closeLists();
            closeMdTable();
            inHtmlList = true;
            htmlBuf += formatInline(trimmed);
            if (htmlListCloseRe.match(trimmed).hasMatch()) {
                inHtmlList = false;
            }
            continue;
        }

        if (inHtmlList) {
            if (!trimmed.isEmpty()) {
                htmlBuf += formatInline(trimmed);
            }
            if (htmlListCloseRe.match(trimmed).hasMatch()) {
                inHtmlList = false;
            }
            continue;
        }

        if (trimmed.isEmpty()) {
            closeLists();
            closeMdTable();
            if (htmlBuf.size() > 600) flushHtml();
            continue;
        }

        // 4. Tablas Markdown (|...|)
        if (trimmed.startsWith(QLatin1Char(124)) && trimmed.endsWith(QLatin1Char(124))) {
            closeLists();
            static const QRegularExpression sepRe(QStringLiteral(R"(^\|[\s:\-\|]+\|$)"));
            if (sepRe.match(trimmed).hasMatch()) {
                tableHeaderDone = true;
                continue;
            }
            if (!inMdTable) {
                flushHtml();
                htmlBuf += QStringLiteral(R"(<table width="100%" border="1" bordercolor="#313244" cellspacing="0" cellpadding="6" style="background-color:#181825;">)");
                inMdTable = true;
                tableHeaderDone = false;
            }
            const QStringList cells = trimmed.mid(1, trimmed.size() - 2).split(QLatin1Char(124));
            htmlBuf += QStringLiteral("<tr>");
            for (const QString &c : cells) {
                if (!tableHeaderDone) {
                    htmlBuf += QStringLiteral(R"(<th align="left" style="background-color:#1e1e2e;color:#cba6f7;">)") + formatInline(c.trimmed()) + QStringLiteral("</th>");
                } else {
                    htmlBuf += QStringLiteral(R"(<td style="color:#cdd6f4;">)") + formatInline(c.trimmed()) + QStringLiteral("</td>");
                }
            }
            htmlBuf += QStringLiteral("</tr>");
            continue;
        } else if (inMdTable) {
            closeMdTable();
        }

        if (trimmed == QStringLiteral("---") || trimmed == QStringLiteral("***")) {
            closeLists();
            htmlBuf += QStringLiteral("<hr/>");
            flushHtml();
            continue;
        }

        // 5. Citas y alertas GFM (> [!NOTE], > [!TIP], etc.)
        if (trimmed.startsWith(QStringLiteral(">"))) {
            closeLists();
            const QString qBody = trimmed.mid(1).trimmed();
            const auto alertMatch = gfmAlertRe.match(qBody);
            if (alertMatch.hasMatch()) {
                const QString kind = alertMatch.captured(1).toUpper();
                htmlBuf += QStringLiteral(R"(<p style="margin-left:12px;margin-bottom:4px;color:#89b4fa;font-weight:bold;">)") + kind + QStringLiteral("</p>");
            } else if (!qBody.isEmpty()) {
                htmlBuf += QStringLiteral(R"(<p style="margin-left:12px;color:#a6adc8;font-style:italic;margin-bottom:6px;">)") + formatInline(qBody) + QStringLiteral("</p>");
            }
            continue;
        }

        // 6. Encabezados
        if (trimmed.startsWith(QStringLiteral("#### "))) {
            flushHtml();
            htmlBuf += QStringLiteral(R"(<h4 style="margin-top:8px;margin-bottom:4px;color:#cdd6f4;">)") + formatInline(trimmed.mid(5)) + QStringLiteral("</h4>");
            continue;
        }
        if (trimmed.startsWith(QStringLiteral("### "))) {
            flushHtml();
            htmlBuf += QStringLiteral(R"(<h3 style="margin-top:10px;margin-bottom:4px;color:#cdd6f4;">)") + formatInline(trimmed.mid(4)) + QStringLiteral("</h3>");
            continue;
        }
        if (trimmed.startsWith(QStringLiteral("## "))) {
            flushHtml();
            htmlBuf += QStringLiteral(R"(<h2 style="margin-top:12px;margin-bottom:6px;color:#cdd6f4;">)") + formatInline(trimmed.mid(3)) + QStringLiteral("</h2>");
            continue;
        }
        if (trimmed.startsWith(QStringLiteral("# "))) {
            flushHtml();
            htmlBuf += QStringLiteral(R"(<h1 style="margin-top:12px;margin-bottom:6px;color:#cdd6f4;">)") + formatInline(trimmed.mid(2)) + QStringLiteral("</h1>");
            continue;
        }

        // 7. Listas con viñetas (- / *)
        if (trimmed.startsWith(QStringLiteral("- ")) || trimmed.startsWith(QStringLiteral("* "))) {
            if (inOl) { htmlBuf += QStringLiteral("</ol>"); inOl = false; }
            if (!inUl) {
                htmlBuf += QStringLiteral(R"(<ul style="margin-top:4px;margin-bottom:8px;">)");
                inUl = true;
            }
            htmlBuf += QStringLiteral(R"(<li style="margin-bottom:4px;">)") + formatInline(trimmed.mid(2)) + QStringLiteral("</li>");
            continue;
        }

        // 8. Listas numeradas (1. / 2. / 4. )
        const auto olMatch = olItemRe.match(trimmed);
        if (olMatch.hasMatch()) {
            if (inUl) { htmlBuf += QStringLiteral("</ul>"); inUl = false; }
            if (!inOl) {
                htmlBuf += QStringLiteral(R"(<ol style="margin-top:4px;margin-bottom:8px;">)");
                inOl = true;
            }
            htmlBuf += QStringLiteral(R"(<li style="margin-bottom:4px;">)") + formatInline(olMatch.captured(1)) + QStringLiteral("</li>");
            continue;
        }

        closeLists();
        const QString formatted = formatInline(trimmed);
        if (!formatted.trimmed().isEmpty()) {
            htmlBuf += QStringLiteral(R"(<p style="margin-top:0px;margin-bottom:8px;line-height:140%;">)") + formatted + QStringLiteral("</p>");
        }
    }

    flushHtml();
    return blocks;
}
