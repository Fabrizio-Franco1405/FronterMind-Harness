#pragma once

#include <QObject>
#include <QTimer>
#include <QVariantList>
#include "hub/HfHubService.h"

class HubViewModel : public QObject {
    Q_OBJECT

    Q_PROPERTY(QVariantList searchResults READ searchResults NOTIFY searchResultsChanged)
    Q_PROPERTY(QVariantList installedModels READ installedModels NOTIFY installedModelsChanged)
    Q_PROPERTY(bool isSearching READ isSearching NOTIFY isSearchingChanged)
    Q_PROPERTY(QString selectedModelId READ selectedModelId NOTIFY detailChanged)
    Q_PROPERTY(QString selectedReadme READ selectedReadme NOTIFY detailChanged)
    Q_PROPERTY(QVariantList readmeBlocks READ readmeBlocks NOTIFY detailChanged)
    Q_PROPERTY(QVariantList quantFiles READ quantFiles NOTIFY detailChanged)
    Q_PROPERTY(bool isLoadingDetail READ isLoadingDetail NOTIFY isLoadingDetailChanged)

    Q_PROPERTY(bool isDownloading READ isDownloading NOTIFY downloadChanged)
    Q_PROPERTY(QString downloadingFile READ downloadingFile NOTIFY downloadChanged)
    Q_PROPERTY(double downloadProgress READ downloadProgress NOTIFY downloadChanged)
    Q_PROPERTY(QString downloadSpeedText READ downloadSpeedText NOTIFY downloadChanged)
    Q_PROPERTY(QString downloadEtaText READ downloadEtaText NOTIFY downloadChanged)
    Q_PROPERTY(QString downloadSizeText READ downloadSizeText NOTIFY downloadChanged)

public:
    explicit HubViewModel(QObject *parent = nullptr);

    QVariantList searchResults() const { return m_searchResults; }
    QVariantList installedModels() const { return m_installedModels; }
    bool isSearching() const { return m_isSearching; }
    QString selectedModelId() const { return m_selectedModelId; }
    QString selectedReadme() const { return m_selectedReadme; }
    QVariantList readmeBlocks() const { return m_readmeBlocks; }
    QVariantList quantFiles() const { return m_quantFiles; }
    bool isLoadingDetail() const { return m_isLoadingDetail; }

    bool isDownloading() const { return m_download.isActive; }
    QString downloadingFile() const { return m_download.filename; }
    double downloadProgress() const;
    QString downloadSpeedText() const;
    QString downloadEtaText() const;
    QString downloadSizeText() const;

    Q_INVOKABLE void setSearchQuery(const QString &query);
    Q_INVOKABLE void selectModel(const QString &modelId);
    Q_INVOKABLE void clearSelection();
    Q_INVOKABLE void refreshInstalled();
    Q_INVOKABLE void downloadQuant(const QString &modelId, const QString &filename, const QString &url);
    Q_INVOKABLE void cancelDownload();
    Q_INVOKABLE void uninstallQuant(const QString &modelId, const QString &filename);

signals:
    void searchResultsChanged();
    void installedModelsChanged();
    void isSearchingChanged();
    void detailChanged();
    void isLoadingDetailChanged();
    void downloadChanged();
    void modelInstalled(const QString &modelId, const QString &filename, const QString &localPath);
    void errorOccurred(const QString &message);

private:
    static QString formatBytes(qint64 bytes);
    static QString formatEta(qint64 seconds);
    static QString renderMarkdownHtml(const QString &md);
    static QVariantList parseMarkdownBlocks(const QString &md);

    fm::hub::HfHubService *m_service = nullptr;
    QTimer m_debounceTimer;
    QString m_pendingQuery;

    QVariantList m_searchResults;
    QVariantList m_installedModels;
    bool m_isSearching = false;

    QString m_selectedModelId;
    QString m_selectedReadme;
    QVariantList m_readmeBlocks;
    QVariantList m_quantFiles;
    bool m_isLoadingDetail = false;

    fm::hub::DownloadProgress m_download;
};
