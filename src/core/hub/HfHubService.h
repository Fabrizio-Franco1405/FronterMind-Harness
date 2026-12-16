#pragma once

#include "HubTypes.h"
#include "HfSearchCache.h"
#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QFile>
#include <QElapsedTimer>

namespace fm::hub {

class HfHubService : public QObject {
    Q_OBJECT
public:
    explicit HfHubService(QObject *parent = nullptr);
    ~HfHubService() override;

    QString modelsRootDir() const;
    QString localPathFor(const QString &modelId, const QString &filename) const;
    QList<HfQuantFile> listInstalledModels() const;

    void searchModels(const QString &query, int limit = 30);
    void fetchModelDetail(const QString &modelId);

    void startDownload(const QString &modelId, const QString &filename, const QString &url);
    void cancelDownload();
    bool uninstallModel(const QString &modelId, const QString &filename);

signals:
    void searchResultsReady(const QList<HfModelSummary> &results, bool fromCache);
    void modelDetailReady(const HfModelDetail &detail);
    void downloadProgressChanged(const DownloadProgress &progress);
    void modelInstalled(const QString &modelId, const QString &filename, const QString &localPath);
    void modelUninstalled(const QString &modelId, const QString &filename);
    void errorOccurred(const QString &message);

private:
    static QString sanitizeReadme(QString md);
    void abortDetailRequests();

    QNetworkAccessManager *m_network = nullptr;
    HfSearchCache m_cache;

    QNetworkReply *m_activeSearchReply = nullptr;
    QNetworkReply *m_activeTreeReply = nullptr;
    QNetworkReply *m_activeReadmeReply = nullptr;
    QNetworkReply *m_activeDownloadReply = nullptr;
    QFile *m_downloadFile = nullptr;
    QElapsedTimer m_speedTimer;
    qint64 m_lastBytes = 0;
    double m_emaSpeed = 0.0;
    DownloadProgress m_currentDownload;
};

} // namespace fm::hub
