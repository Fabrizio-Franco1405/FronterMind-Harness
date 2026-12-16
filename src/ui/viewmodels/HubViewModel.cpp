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
                m_selectedReadme = renderMarkdownHtml(detail.readmeMarkdown);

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
    const QStringList lines = md.split(QLatin1Char(10));
    QString html;
    html.reserve(md.size() * 2);

    bool inCode = false;
    bool inList = false;
    bool inTable = false;
    bool tableHeaderDone = false;
    QStringList codeBuf;

    auto closeList = [&]() {
        if (inList) { html += QStringLiteral("</ul>"); inList = false; }
    };
    auto closeTable = [&]() {
        if (inTable) { html += QStringLiteral("</table>"); inTable = false; tableHeaderDone = false; }
    };
    auto formatInline = [](QString s) -> QString {
        s = s.toHtmlEscaped();
        static const QRegularExpression codeRe(QStringLiteral(R"(`([^`]+)`)"));
        s.replace(codeRe, QStringLiteral(R"(<code style="background-color:#11111b;color:#cba6f7;font-family:monospace;">\1</code>)"));
        static const QRegularExpression linkRe(QStringLiteral(R"(\[([^\]]+)\]\((https?://[^\)]+)\))"));
        s.replace(linkRe, QStringLiteral(R"(<a href="\2" style="color:#89b4fa;text-decoration:none;">\1</a>)"));
        static const QRegularExpression boldRe(QStringLiteral(R"(\*\*([^\*]+)\*\*)"));
        s.replace(boldRe, QStringLiteral(R"(<b>\1</b>)"));
        static const QRegularExpression italicRe(QStringLiteral(R"(\*([^\*]+)\*)"));
        s.replace(italicRe, QStringLiteral(R"(<i>\1</i>)"));
        return s;
    };

    for (const QString &rawLine : lines) {
        const QString trimmed = rawLine.trimmed();

        if (trimmed.startsWith(QStringLiteral("```"))) {
            closeList();
            closeTable();
            if (!inCode) {
                inCode = true;
                codeBuf.clear();
            } else {
                html += QStringLiteral(R"(<pre style="background-color:#11111b;color:#cdd6f4;font-family:monospace;padding:10px;margin-top:6px;margin-bottom:10px;white-space:pre-wrap;">)")
                     + codeBuf.join(QLatin1Char(10)).toHtmlEscaped()
                     + QStringLiteral("</pre>");
                inCode = false;
            }
            continue;
        }

        if (inCode) {
            codeBuf.append(rawLine);
            continue;
        }

        if (trimmed.isEmpty()) {
            closeList();
            closeTable();
            continue;
        }

        if (trimmed.startsWith(QLatin1Char(124)) && trimmed.endsWith(QLatin1Char(124))) {
            closeList();
            static const QRegularExpression sepRe(QStringLiteral(R"(^\|[\s:\-\|]+\|$)"));
            if (sepRe.match(trimmed).hasMatch()) {
                tableHeaderDone = true;
                continue;
            }
            if (!inTable) {
                html += QStringLiteral(R"(<table width="100%" border="1" bordercolor="#313244" cellspacing="0" cellpadding="6" style="margin-top:8px;margin-bottom:12px;background-color:#11111b;">)");
                inTable = true;
                tableHeaderDone = false;
            }
            const QStringList cells = trimmed.mid(1, trimmed.size() - 2).split(QLatin1Char(124));
            html += QStringLiteral("<tr>");
            for (const QString &c : cells) {
                if (!tableHeaderDone) {
                    html += QStringLiteral(R"(<th align="left" style="background-color:#181825;color:#cba6f7;">)") + formatInline(c.trimmed()) + QStringLiteral("</th>");
                } else {
                    html += QStringLiteral(R"(<td style="color:#cdd6f4;">)") + formatInline(c.trimmed()) + QStringLiteral("</td>");
                }
            }
            html += QStringLiteral("</tr>");
            continue;
        } else {
            closeTable();
        }

        if (trimmed.startsWith(QStringLiteral("### "))) {
            closeList();
            html += QStringLiteral(R"(<h3 style="margin-top:12px;margin-bottom:4px;color:#cdd6f4;">)") + formatInline(trimmed.mid(4)) + QStringLiteral("</h3>");
            continue;
        }
        if (trimmed.startsWith(QStringLiteral("## "))) {
            closeList();
            html += QStringLiteral(R"(<h2 style="margin-top:14px;margin-bottom:6px;color:#cdd6f4;">)") + formatInline(trimmed.mid(3)) + QStringLiteral("</h2>");
            continue;
        }
        if (trimmed.startsWith(QStringLiteral("# "))) {
            closeList();
            html += QStringLiteral(R"(<h1 style="margin-top:14px;margin-bottom:6px;color:#cdd6f4;">)") + formatInline(trimmed.mid(2)) + QStringLiteral("</h1>");
            continue;
        }

        if (trimmed.startsWith(QStringLiteral("- ")) || trimmed.startsWith(QStringLiteral("* "))) {
            if (!inList) {
                html += QStringLiteral(R"(<ul style="margin-top:4px;margin-bottom:8px;">)");
                inList = true;
            }
            html += QStringLiteral(R"(<li style="margin-bottom:3px;">)") + formatInline(trimmed.mid(2)) + QStringLiteral("</li>");
            continue;
        }

        closeList();
        html += QStringLiteral(R"(<p style="margin-top:0px;margin-bottom:8px;line-height:135%;">)") + formatInline(trimmed) + QStringLiteral("</p>");
    }

    closeList();
    closeTable();
    return html;
}
