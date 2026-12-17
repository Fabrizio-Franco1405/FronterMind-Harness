#pragma once

#include <QString>
#include <QStringList>
#include <QList>
#include <QtTypes>

namespace fm::hub {

struct HfModelSummary {
    QString id;
    QString author;
    QString name;
    QStringList tags;
    qint64 downloads = 0;
    qint64 likes = 0;
    QString lastModified;
};

struct HfQuantFile {
    QString modelId;
    QString filename;
    QString downloadUrl;
    QString quantTag;
    QString bitsLabel;
    double bitsPerWeight = 0.0;
    qint64 sizeBytes = 0;
    qint64 estimatedVramBytes = 0;
    bool isInstalled = false;
    QString localPath;
};

struct HfModelDetail {
    QString id;
    QString readmeMarkdown;
    QList<HfQuantFile> quantFiles;
};

struct DownloadProgress {
    QString modelId;
    QString filename;
    qint64 bytesReceived = 0;
    qint64 bytesTotal = 0;
    double speedBytesPerSec = 0.0;
    qint64 etaSeconds = -1;
    bool isActive = false;
    bool isFinished = false;
    QString error;
};

} // namespace fm::hub
