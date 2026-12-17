// ============================================================================
// ARCHIVO: src/ui/viewmodels/UpdateViewModel.h
// RESPONSABILIDAD ÚNICA (SRP): Comprobación de actualizaciones vía GitHub
// Releases API y detección de entorno Microsoft Store (MSIX) en Windows.
// ============================================================================
#pragma once

#include <QObject>
#include <QString>
#include <QNetworkAccessManager>

class UpdateViewModel : public QObject {
    Q_OBJECT

    Q_PROPERTY(QString currentVersion READ currentVersion CONSTANT)
    Q_PROPERTY(QString latestVersion READ latestVersion NOTIFY updateStatusChanged)
    Q_PROPERTY(QString releaseUrl READ releaseUrl NOTIFY updateStatusChanged)
    Q_PROPERTY(QString releaseNotes READ releaseNotes NOTIFY updateStatusChanged)
    Q_PROPERTY(bool updateAvailable READ updateAvailable NOTIFY updateStatusChanged)
    Q_PROPERTY(bool isChecking READ isChecking NOTIFY isCheckingChanged)
    Q_PROPERTY(bool isMicrosoftStoreBuild READ isMicrosoftStoreBuild CONSTANT)

public:
    explicit UpdateViewModel(QObject *parent = nullptr);

    QString currentVersion() const { return m_currentVersion; }
    QString latestVersion() const { return m_latestVersion; }
    QString releaseUrl() const { return m_releaseUrl; }
    QString releaseNotes() const { return m_releaseNotes; }
    bool updateAvailable() const { return m_updateAvailable; }
    bool isChecking() const { return m_isChecking; }
    bool isMicrosoftStoreBuild() const { return m_isStoreBuild; }

    Q_INVOKABLE void checkForUpdates();
    Q_INVOKABLE void openUpdatePage() const;

signals:
    void updateStatusChanged();
    void isCheckingChanged();
    void checkFailed(const QString &error);

private:
    static bool detectMicrosoftStorePackage();

    QNetworkAccessManager *m_network = nullptr;

    // Ajusta estos 3 valores con tu repositorio real y tu Store Product ID
    QString m_repoOwner     = QStringLiteral("Fabrizio-Franco1405");
    QString m_repoName      = QStringLiteral("FronterMind-Harness");
    QString m_storeAppId    = QStringLiteral("TU_MICROSOFT_STORE_ID"); // Ej: 9NBLGGH4NNS1

    QString m_currentVersion = QStringLiteral("0.3.0");
    QString m_latestVersion;
    QString m_releaseUrl;
    QString m_releaseNotes;

    bool m_updateAvailable = false;
    bool m_isChecking      = false;
    bool m_isStoreBuild    = false;
};
