// ============================================================================
// ARCHIVO: src/ui/viewmodels/UpdateViewModel.cpp
// ============================================================================
#include "UpdateViewModel.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QVersionNumber>
#include <QDesktopServices>
#include <QUrl>

#ifdef _WIN32
#include <windows.h>
#include <appmodel.h>
#endif

UpdateViewModel::UpdateViewModel(QObject *parent)
    : QObject(parent)
    , m_network(new QNetworkAccessManager(this))
    , m_isStoreBuild(detectMicrosoftStorePackage())
{
}

// ============================================================================
// SECCIÓN 1: DETECCIÓN NATIVA DE ENTORNO MICROSOFT STORE (MSIX)
// ============================================================================
bool UpdateViewModel::detectMicrosoftStorePackage() {
#ifdef _WIN32
    UINT32 length = 0;
    const LONG rc = GetCurrentPackageFullName(&length, nullptr);
    // APPMODEL_ERROR_NO_PACKAGE (15700) indica ejecución standalone (.exe normal)
    return (rc != APPMODEL_ERROR_NO_PACKAGE);
#else
    return false;
#endif
}

// ============================================================================
// SECCIÓN 2: CONSULTA A LA API DE GITHUB RELEASES
// ============================================================================
void UpdateViewModel::checkForUpdates() {
    if (m_isChecking) return;

    // Si corre desde Microsoft Store, Windows gestiona las actualizaciones automáticamente
    if (m_isStoreBuild) {
        m_updateAvailable = false;
        emit updateStatusChanged();
        return;
    }

    m_isChecking = true;
    emit isCheckingChanged();

    const QUrl apiUrl(QStringLiteral("https://api.github.com/repos/%1/%2/releases/latest")
                          .arg(m_repoOwner, m_repoName));

    QNetworkRequest request(apiUrl);
    // La API de GitHub exige obligatoriamente un User-Agent válido
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("FronterMind-Harness/%1").arg(m_currentVersion));
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setTransferTimeout(5000);

    QNetworkReply *reply = m_network->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        m_isChecking = false;
        emit isCheckingChanged();

        if (reply->error() != QNetworkReply::NoError) {
            emit checkFailed(reply->errorString());
            return;
        }

        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        if (!doc.isObject()) return;

        const QJsonObject obj = doc.object();
        QString tagName = obj["tag_name"].toString().trimmed();
        if (tagName.startsWith('v', Qt::CaseInsensitive)) {
            tagName.remove(0, 1);
        }

        if (tagName.isEmpty()) return;

        const QVersionNumber currentVer = QVersionNumber::fromString(m_currentVersion);
        const QVersionNumber remoteVer  = QVersionNumber::fromString(tagName);

        m_latestVersion   = tagName;
        m_releaseUrl      = obj["html_url"].toString();
        m_releaseNotes    = obj["body"].toString();
        m_updateAvailable = (QVersionNumber::compare(remoteVer, currentVer) > 0);

        emit updateStatusChanged();
    });
}

// ============================================================================
// SECCIÓN 3: APERTURA DE PÁGINA DE ACTUALIZACIÓN (STORE O GITHUB)
// ============================================================================
void UpdateViewModel::openUpdatePage() const {
    if (m_isStoreBuild && !m_storeAppId.isEmpty()) {
        QDesktopServices::openUrl(QUrl(QStringLiteral("ms-windows-store://pdp/?ProductId=%1").arg(m_storeAppId)));
        return;
    }

    if (!m_releaseUrl.isEmpty()) {
        QDesktopServices::openUrl(QUrl(m_releaseUrl));
    }
}
