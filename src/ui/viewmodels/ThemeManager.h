// ============================================================================
// ARCHIVO: src/ui/viewmodels/ThemeManager.h
// RESPONSABILIDAD ÚNICA (SRP): Gestión completa de temas, colores HEX editables,
// fuentes tipográficas y restauración por defecto para AppearanceView.qml.
// ============================================================================
#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

class ThemeManager : public QObject {
    Q_OBJECT

    // --- SECCIÓN 1: PALETA DE COLORES (LECTURA Y ESCRITURA PARA HEX PERSONALIZADO) ---
    Q_PROPERTY(QString currentTheme READ currentTheme WRITE setTheme NOTIFY themeChanged)
    Q_PROPERTY(QStringList availableThemes READ availableThemes CONSTANT)

    Q_PROPERTY(QString bgDarkest READ bgDarkest WRITE setBgDarkest NOTIFY themeChanged)
    Q_PROPERTY(QString bgSidebar READ bgSidebar WRITE setBgSidebar NOTIFY themeChanged)
    Q_PROPERTY(QString bgBase READ bgBase WRITE setBgBase NOTIFY themeChanged)
    Q_PROPERTY(QString bgSurface READ bgSurface WRITE setBgSurface NOTIFY themeChanged)
    Q_PROPERTY(QString borderColor READ borderColor WRITE setBorderColor NOTIFY themeChanged)

    Q_PROPERTY(QString textPrimary READ textPrimary WRITE setTextPrimary NOTIFY themeChanged)
    Q_PROPERTY(QString textSecondary READ textSecondary WRITE setTextSecondary NOTIFY themeChanged)
    Q_PROPERTY(QString accentColor READ accentColor WRITE setAccentColor NOTIFY themeChanged)
    Q_PROPERTY(QString userBubbleColor READ userBubbleColor WRITE setUserBubbleColor NOTIFY themeChanged)

    // --- SECCIÓN 2: TIPOGRAFÍA Y LISTAS DE FUENTES ---
    Q_PROPERTY(QString fontFamily READ fontFamily WRITE setFontFamily NOTIFY themeChanged)
    Q_PROPERTY(QString monoFontFamily READ monoFontFamily WRITE setMonoFontFamily NOTIFY themeChanged)
    Q_PROPERTY(int baseFontSize READ baseFontSize WRITE setBaseFontSize NOTIFY themeChanged)
    Q_PROPERTY(QStringList systemFonts READ availableFonts CONSTANT)
    Q_PROPERTY(QStringList availableFonts READ availableFonts CONSTANT)
    Q_PROPERTY(QStringList monoFonts READ availableMonoFonts CONSTANT)
    Q_PROPERTY(QStringList availableMonoFonts READ availableMonoFonts CONSTANT)

public:
    explicit ThemeManager(QObject *parent = nullptr);
    ~ThemeManager() override = default;

    QString currentTheme() const { return m_currentTheme; }
    QStringList availableThemes() const;
    QStringList availableFonts() const;
    QStringList availableMonoFonts() const;

    QString bgDarkest() const { return m_bgDarkest; }
    QString bgSidebar() const { return m_bgSidebar; }
    QString bgBase() const { return m_bgBase; }
    QString bgSurface() const { return m_bgSurface; }
    QString borderColor() const { return m_borderColor; }

    QString textPrimary() const { return m_textPrimary; }
    QString textSecondary() const { return m_textSecondary; }
    QString accentColor() const { return m_accentColor; }
    QString userBubbleColor() const { return m_userBubbleColor; }

    QString fontFamily() const { return m_fontFamily; }
    QString monoFontFamily() const { return m_monoFontFamily; }
    int baseFontSize() const { return m_baseFontSize; }

    // --- Setters e Invocables desde AppearanceView.qml ---
    Q_INVOKABLE void setTheme(const QString &themeName);
    Q_INVOKABLE void applyTheme(const QString &themeName) { setTheme(themeName); }
    Q_INVOKABLE void applyPreset(const QString &themeName) { setTheme(themeName); }
    Q_INVOKABLE void resetToDefault();
    Q_INVOKABLE void resetDefaults() { resetToDefault(); }

    void setBgDarkest(const QString &c);
    void setBgSidebar(const QString &c);
    void setBgBase(const QString &c);
    void setBgSurface(const QString &c);
    void setBorderColor(const QString &c);
    void setTextPrimary(const QString &c);
    void setTextSecondary(const QString &c);
    void setAccentColor(const QString &c);
    void setUserBubbleColor(const QString &c);

    void setFontFamily(const QString &family);
    void setMonoFontFamily(const QString &family);
    void setBaseFontSize(int pixelSize);

signals:
    void themeChanged();
    void fontChanged();

private:
    void applyPaletteForTheme(const QString &themeName);
    void loadSettings();
    void saveSettings() const;

    QString m_currentTheme    = QStringLiteral("Catppuccin Mocha");
    QString m_bgDarkest       = QStringLiteral("#11111b");
    QString m_bgSidebar       = QStringLiteral("#181825");
    QString m_bgBase          = QStringLiteral("#1e1e2e");
    QString m_bgSurface       = QStringLiteral("#313244");
    QString m_borderColor     = QStringLiteral("#45475a");
    QString m_textPrimary     = QStringLiteral("#cdd6f4");
    QString m_textSecondary   = QStringLiteral("#a6adc8");
    QString m_accentColor     = QStringLiteral("#cba6f7");
    QString m_userBubbleColor = QStringLiteral("#89b4fa");

    QString m_fontFamily      = QStringLiteral("Inter");
    QString m_monoFontFamily  = QStringLiteral("JetBrains Mono");
    int m_baseFontSize        = 13;
};
