#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>

class I18nManager : public QObject {
    Q_OBJECT

    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(QString resolvedLanguage READ resolvedLanguage NOTIFY languageChanged)
    Q_PROPERTY(QVariantMap t READ strings NOTIFY languageChanged)

public:
    explicit I18nManager(QObject *parent = nullptr);

    QString language() const { return m_language; }
    QString resolvedLanguage() const { return m_resolved; }
    QVariantMap strings() const { return m_strings; }

    Q_INVOKABLE void setLanguage(const QString &lang);

signals:
    void languageChanged();

private:
    void rebuildStrings();
    static QString resolveSystemLanguage();
    static QVariantMap spanishStrings();
    static QVariantMap englishStrings();

    QString m_language;
    QString m_resolved;
    QVariantMap m_strings;
};
