#include "HfHubService.h"
#include "QuantizationParser.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QScopeGuard>
#include <QStandardPaths>
#include <QSettings>
#include <QUrl>
#include <QUrlQuery>
#include <algorithm>
#include <memory>

namespace fm::hub {

HfHubService::HfHubService(QObject *parent)
    : QObject(parent), m_network(new QNetworkAccessManager(this)) {}

HfHubService::~HfHubService() {
    abortDetailRequests();
    cancelDownload();
}

QString HfHubService::sanitizeReadme(QString md) {
    // 1. Quitar frontmatter YAML
    static const QRegularExpression yamlRe(QStringLiteral(R"(^---\r?\n[\s\S]*?\r?\n---\r?\n?)"));
    md.remove(yamlRe);

    // 2. Quitar imágenes Markdown ![alt](url) y enlaces con imagen [![alt](img)](url)
    static const QRegularExpression mdImgLinkRe(QStringLiteral(R"(\[!\[[^\]]*\]\([^\)]*\)\]\([^\)]*\))"));
    md.remove(mdImgLinkRe);
    static const QRegularExpression mdImgRe(QStringLiteral(R"(!\[[^\]]*\]\([^\)]*\))"));
    md.remove(mdImgRe);

    // 3. Quitar bloques HTML pesados (<svg>, <img>, <picture>, <video>, <style>, <script>)
    static const QRegularExpression svgRe(QStringLiteral(R"(<svg\b[\s\S]*?</svg>)"), QRegularExpression::CaseInsensitiveOption);
    md.remove(svgRe);
    static const QRegularExpression styleRe(QStringLiteral(R"(<style\b[\s\S]*?</style>)"), QRegularExpression::CaseInsensitiveOption);
    md.remove(styleRe);
    static const QRegularExpression htmlTagRe(QStringLiteral(R"(</?(img|picture|source|video|iframe|div|span|p|a|br|hr|table|thead|tbody|tr|td|th|details|summary|center|align)\b[^>]*>)"), QRegularExpression::CaseInsensitiveOption);
    md.remove(htmlTagRe);

    // 4. Compactar líneas vacías excesivas
    static const QRegularExpression multiBlankRe(QStringLiteral(R"(\n{3,})"));
    md.replace(multiBlankRe, QStringLiteral("\n\n"));

    constexpr int maxLen = 24000;
    if (md.size() > maxLen) {
    }

    const QString trimmed = md.trimmed();
    return trimmed.isEmpty()
        ? QStringLiteral("_No hay ficha técnica disponible para este modelo._")
        : trimmed;
}

void HfHubService::abortDetailRequests() {
    if (auto *reply = m_activeTreeReply) {
        m_activeTreeReply = nullptr;
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
    }
    if (auto *reply = m_activeReadmeReply) {
        m_activeReadmeReply = nullptr;
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
    }
}

QString HfHubService::modelsRootDir() const {
    QSettings s(QStringLiteral("FronterMind"), QStringLiteral("Harness"));
    const QString defaultDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/models");
    const QString configured = s.value(QStringLiteral("hub/modelsDir"), defaultDir).toString().trimmed();
    QDir dir(configured.isEmpty() ? defaultDir : configured);
    if (!dir.exists()) dir.mkpath(QStringLiteral("."));
    return dir.absolutePath();
}

QString HfHubService::localPathFor(const QString &modelId, const QString &filename) const {
    return modelsRootDir() + QStringLiteral("/") + modelId + QStringLiteral("/") + filename;
}

QList<HfQuantFile> HfHubService::listInstalledModels() const {
    QList<HfQuantFile> installed;
    const QString root = modelsRootDir();
    QDir rootDir(root);
    QDirIterator it(root, QStringList{QStringLiteral("*.gguf")}, QDir::Files, QDirIterator::Subdirectories);

    while (it.hasNext()) {
        const QString fullPath = it.next();
        const QFileInfo fi(fullPath);
        const QString rel = rootDir.relativeFilePath(fi.absolutePath());
        const auto quantInfo = QuantizationParser::parse(fi.fileName());

        HfQuantFile qf;
        qf.modelId = rel;
        qf.filename = fi.fileName();
        qf.quantTag = quantInfo.tag;
        qf.bitsLabel = quantInfo.bitsLabel;
        qf.bitsPerWeight = quantInfo.bitsPerWeight;
        qf.sizeBytes = fi.size();
        qf.estimatedVramBytes = QuantizationParser::estimateVramBytes(fi.size());
        qf.isInstalled = true;
        qf.localPath = fullPath;
        installed.append(qf);
    }

    std::sort(installed.begin(), installed.end(), [](const HfQuantFile &a, const HfQuantFile &b) {
        return a.filename.compare(b.filename, Qt::CaseInsensitive) < 0;
    });
    return installed;
}

void HfHubService::searchModels(const QString &query, int limit) {
    if (auto exact = m_cache.getExact(query); exact.has_value()) {
        emit searchResultsReady(*exact, true);
        return;
    }
    const auto prefixHits = m_cache.getPrefixFiltered(query);
    if (!prefixHits.isEmpty()) {
        emit searchResultsReady(prefixHits, true);
    }

    if (auto *reply = m_activeSearchReply) {
        m_activeSearchReply = nullptr;
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
    }

    QUrl url(QStringLiteral("https://huggingface.co/api/models"));
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("filter"), QStringLiteral("gguf"));
    q.addQueryItem(QStringLiteral("sort"), QStringLiteral("downloads"));
    q.addQueryItem(QStringLiteral("direction"), QStringLiteral("-1"));
    q.addQueryItem(QStringLiteral("limit"), QString::number(limit));
    if (!query.trimmed().isEmpty()) {
        q.addQueryItem(QStringLiteral("search"), query.trimmed());
    }
    url.setQuery(q);

    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("FronterMind-Harness/0.2"));
    m_activeSearchReply = m_network->get(req);

    connect(m_activeSearchReply, &QNetworkReply::finished, this, [this, query]() {
        auto *reply = m_activeSearchReply;
        m_activeSearchReply = nullptr;
        if (!reply) return;

        const auto guard = QScopeGuard([reply]() { reply->deleteLater(); });
        if (reply->error() == QNetworkReply::OperationCanceledError) return;
        if (reply->error() != QNetworkReply::NoError) {
            emit errorOccurred(reply->errorString());
            return;
        }

        const auto doc = QJsonDocument::fromJson(reply->readAll());
        QList<HfModelSummary> list;
        for (const auto &val : doc.array()) {
            const auto obj = val.toObject();
            const QString id = obj.value(QStringLiteral("id")).toString();
            const auto parts = id.split(QStringLiteral("/"));

            HfModelSummary item;
            item.id = id;
            item.author = parts.size() > 1 ? parts.first() : QString();
            item.name = parts.size() > 1 ? parts.last() : id;
            item.downloads = obj.value(QStringLiteral("downloads")).toInteger();
            item.likes = obj.value(QStringLiteral("likes")).toInteger();
            item.lastModified = obj.value(QStringLiteral("lastModified")).toString();

            const auto tagsArr = obj.value(QStringLiteral("tags")).toArray();
            for (const auto &t : tagsArr) {
                const QString ts = t.toString();
                if (ts.startsWith(QStringLiteral("arxiv:")) || ts.startsWith(QStringLiteral("region:")) || ts.startsWith(QStringLiteral("base_model:")))
                    continue;
                item.tags.append(ts);
                if (item.tags.size() >= 6) break;
            }
            list.append(item);
        }

        m_cache.put(query, list);
        emit searchResultsReady(list, false);
    });
}

void HfHubService::fetchModelDetail(const QString &modelId) {
    abortDetailRequests();

    auto detail = std::make_shared<HfModelDetail>();
    detail->id = modelId;
    auto remaining = std::make_shared<int>(2);
    auto cancelled = std::make_shared<bool>(false);

    auto finishOne = [this, detail, remaining, cancelled]() {
        if (*cancelled) return;
        if (--(*remaining) == 0) {
            std::sort(detail->quantFiles.begin(), detail->quantFiles.end(),
                      [](const HfQuantFile &a, const HfQuantFile &b) {
                          if (a.bitsPerWeight != b.bitsPerWeight)
                              return a.bitsPerWeight < b.bitsPerWeight;
                          return a.sizeBytes < b.sizeBytes;
                      });
            emit modelDetailReady(*detail);
        }
    };

    QUrl treeUrl(QStringLiteral("https://huggingface.co/api/models/") + modelId + QStringLiteral("/tree/main"));
    QNetworkRequest treeReq(treeUrl);
    treeReq.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("FronterMind-Harness/0.2"));
    m_activeTreeReply = m_network->get(treeReq);

    connect(m_activeTreeReply, &QNetworkReply::finished, this, [this, detail, modelId, finishOne, cancelled]() {
        auto *reply = m_activeTreeReply;
        m_activeTreeReply = nullptr;
        if (!reply) return;

        const auto guard = QScopeGuard([reply]() { reply->deleteLater(); });
        if (reply->error() == QNetworkReply::OperationCanceledError) {
            *cancelled = true;
            return;
        }
        if (reply->error() == QNetworkReply::NoError) {
            const auto arr = QJsonDocument::fromJson(reply->readAll()).array();
            for (const auto &v : arr) {
                const auto obj = v.toObject();
                const QString path = obj.value(QStringLiteral("path")).toString();
                if (!path.endsWith(QStringLiteral(".gguf"), Qt::CaseInsensitive)) continue;

                qint64 size = obj.value(QStringLiteral("size")).toInteger();
                if (obj.contains(QStringLiteral("lfs"))) {
                    const qint64 lfsSize = obj.value(QStringLiteral("lfs")).toObject().value(QStringLiteral("size")).toInteger();
                    if (lfsSize > 0) size = lfsSize;
                }

                const auto quantInfo = QuantizationParser::parse(path);
                const QString local = localPathFor(modelId, path);

                HfQuantFile qf;
                qf.modelId = modelId;
                qf.filename = path;
                qf.downloadUrl = QStringLiteral("https://huggingface.co/") + modelId + QStringLiteral("/resolve/main/") + path;
                qf.quantTag = quantInfo.tag;
                qf.bitsLabel = quantInfo.bitsLabel;
                qf.bitsPerWeight = quantInfo.bitsPerWeight;
                qf.sizeBytes = size;
                qf.estimatedVramBytes = QuantizationParser::estimateVramBytes(size);
                qf.localPath = local;
                qf.isInstalled = QFileInfo::exists(local);
                detail->quantFiles.append(qf);
            }
        }
        finishOne();
    });

    QUrl readmeUrl(QStringLiteral("https://huggingface.co/") + modelId + QStringLiteral("/raw/main/README.md"));
    QNetworkRequest readmeReq(readmeUrl);
    readmeReq.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("FronterMind-Harness/0.2"));
    m_activeReadmeReply = m_network->get(readmeReq);

    connect(m_activeReadmeReply, &QNetworkReply::finished, this, [this, detail, finishOne, cancelled]() {
        auto *reply = m_activeReadmeReply;
        m_activeReadmeReply = nullptr;
        if (!reply) return;

        const auto guard = QScopeGuard([reply]() { reply->deleteLater(); });
        if (reply->error() == QNetworkReply::OperationCanceledError) {
            *cancelled = true;
            return;
        }
        if (reply->error() == QNetworkReply::NoError) {
            detail->readmeMarkdown = sanitizeReadme(QString::fromUtf8(reply->readAll()));
        } else {
            detail->readmeMarkdown = QStringLiteral("_No hay ficha técnica disponible para este modelo._");
        }
        finishOne();
    });
}

void HfHubService::startDownload(const QString &modelId, const QString &filename, const QString &url) {
    cancelDownload();

    const QString finalPath = localPathFor(modelId, filename);
    const QString partPath = finalPath + QStringLiteral(".part");

    QFileInfo fi(finalPath);
    QDir().mkpath(fi.absolutePath());

    m_downloadFile = new QFile(partPath, this);
    if (!m_downloadFile->open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        emit errorOccurred(QStringLiteral("No se pudo crear el archivo local para descarga."));
        delete m_downloadFile;
        m_downloadFile = nullptr;
        return;
    }

    m_currentDownload = DownloadProgress{};
    m_currentDownload.modelId = modelId;
    m_currentDownload.filename = filename;
    m_currentDownload.isActive = true;
    m_lastBytes = 0;
    m_emaSpeed = 0.0;
    m_speedTimer.restart();

    QUrl downloadUrl(url);
    QNetworkRequest req(downloadUrl);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("FronterMind-Harness/0.2"));

    m_activeDownloadReply = m_network->get(req);

    connect(m_activeDownloadReply, &QNetworkReply::readyRead, this, [this]() {
        if (m_downloadFile && m_activeDownloadReply) {
            m_downloadFile->write(m_activeDownloadReply->readAll());
        }
    });

    connect(m_activeDownloadReply, &QNetworkReply::downloadProgress, this, [this](qint64 rec, qint64 tot) {
        m_currentDownload.bytesReceived = rec;
        m_currentDownload.bytesTotal = tot;

        const qint64 elapsedMs = m_speedTimer.elapsed();
        if (elapsedMs >= 250) {
            const double instantSpeed = static_cast<double>(rec - m_lastBytes) / (elapsedMs / 1000.0);
            m_emaSpeed = (m_emaSpeed <= 0.0) ? instantSpeed : (0.3 * instantSpeed + 0.7 * m_emaSpeed);
            m_currentDownload.speedBytesPerSec = m_emaSpeed;
            if (tot > 0 && m_emaSpeed > 1.0) {
                m_currentDownload.etaSeconds = static_cast<qint64>((tot - rec) / m_emaSpeed);
            }
            m_lastBytes = rec;
            m_speedTimer.restart();
            emit downloadProgressChanged(m_currentDownload);
        }
    });

    connect(m_activeDownloadReply, &QNetworkReply::finished, this, [this, finalPath, partPath]() {
        auto *reply = m_activeDownloadReply;
        m_activeDownloadReply = nullptr;
        const bool ok = reply && (reply->error() == QNetworkReply::NoError);
        const QString errStr = reply ? reply->errorString() : QString();

        if (m_downloadFile) {
            if (ok && reply) m_downloadFile->write(reply->readAll());
            m_downloadFile->flush();
            m_downloadFile->close();
            m_downloadFile->deleteLater();
            m_downloadFile = nullptr;
        }
        if (reply) reply->deleteLater();

        m_currentDownload.isActive = false;
        if (ok) {
            QFile::remove(finalPath);
            QFile::rename(partPath, finalPath);
            m_currentDownload.isFinished = true;
            emit downloadProgressChanged(m_currentDownload);
            emit modelInstalled(m_currentDownload.modelId, m_currentDownload.filename, finalPath);
        } else {
            QFile::remove(partPath);
            m_currentDownload.error = errStr;
            emit downloadProgressChanged(m_currentDownload);
        }
    });
}

void HfHubService::cancelDownload() {
    if (auto *reply = m_activeDownloadReply) {
        m_activeDownloadReply = nullptr;
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
    }
    if (m_downloadFile) {
        const QString p = m_downloadFile->fileName();
        m_downloadFile->close();
        m_downloadFile->deleteLater();
        m_downloadFile = nullptr;
        QFile::remove(p);
    }
    if (m_currentDownload.isActive) {
        m_currentDownload.isActive = false;
        emit downloadProgressChanged(m_currentDownload);
    }
}

bool HfHubService::uninstallModel(const QString &modelId, const QString &filename) {
    const QString finalPath = localPathFor(modelId, filename);
    QFile::remove(finalPath + QStringLiteral(".part"));
    const bool removed = QFile::remove(finalPath);

    QDir modelDir = QFileInfo(finalPath).dir();
    if (modelDir.isEmpty()) {
        const QString modelFolderName = modelDir.dirName();
        if (modelDir.cdUp()) {
            modelDir.rmdir(modelFolderName);
            if (modelDir.isEmpty()) {
                const QString authorFolderName = modelDir.dirName();
                if (modelDir.cdUp()) modelDir.rmdir(authorFolderName);
            }
        }
    }

    if (removed) emit modelUninstalled(modelId, filename);
    return removed;
}

} // namespace fm::hub
