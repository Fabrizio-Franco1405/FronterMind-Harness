// ============================================================================
// ARCHIVO: src/ui/viewmodels/ThemeManager.cpp
// ============================================================================
#include "ThemeManager.h"
#include <QSettings>
#include <QtGlobal>
#include <QFontDatabase>

ThemeManager::ThemeManager(QObject *parent)
    : QObject(parent)
{
    loadSettings();
}

QStringList ThemeManager::availableThemes() const {
    return {
        QStringLiteral("Catppuccin Mocha"),
        QStringLiteral("Tokyo Night"),
        QStringLiteral("Rose Pine"),
        QStringLiteral("Gruvbox Dark"),
        QStringLiteral("Nord Polar")
    };
}

QStringList ThemeManager::availableFonts() const {
    QStringList families = QFontDatabase::families();
    if (families.isEmpty()) {
        return {QStringLiteral("Inter"), QStringLiteral("Roboto"), QStringLiteral("Noto Sans"), QStringLiteral("Sans Serif")};
    }
    return families;
}

QStringList ThemeManager::availableMonoFonts() const {
    QStringList monoList;
    const QStringList allFamilies = QFontDatabase::families();
    for (const QString &f : allFamilies) {
        if (QFontDatabase::isFixedPitch(f) ||
            f.contains("Mono", Qt::CaseInsensitive) ||
            f.contains("Code", Qt::CaseInsensitive) ||
            f.contains("Consolas", Qt::CaseInsensitive) ||
            f.contains("Terminal", Qt::CaseInsensitive)) {
            monoList.append(f);
        }
    }
    if (monoList.isEmpty()) {
        return {QStringLiteral("JetBrains Mono"), QStringLiteral("Fira Code"), QStringLiteral("Monospace")};
    }
    return monoList;
}

void ThemeManager::applyPaletteForTheme(const QString &themeName) {
    if (themeName.contains("Tokyo", Qt::CaseInsensitive)) {
        m_currentTheme    = QStringLiteral("Tokyo Night");
        m_bgDarkest       = QStringLiteral("#13141c");
        m_bgSidebar       = QStringLiteral("#16161e");
        m_bgBase          = QStringLiteral("#1a1b26");
        m_bgSurface       = QStringLiteral("#24283b");
        m_borderColor     = QStringLiteral("#414868");
        m_textPrimary     = QStringLiteral("#c0caf5");
        m_textSecondary   = QStringLiteral("#9aa5ce");
        m_accentColor     = QStringLiteral("#7aa2f7");
        m_userBubbleColor = QStringLiteral("#bb9af7");
    }
    else if (themeName.contains("Rose", Qt::CaseInsensitive)) {
        m_currentTheme    = QStringLiteral("Rose Pine");
        m_bgDarkest       = QStringLiteral("#14121d");
        m_bgSidebar       = QStringLiteral("#191724");
        m_bgBase          = QStringLiteral("#1f1d2e");
        m_bgSurface       = QStringLiteral("#26233a");
        m_borderColor     = QStringLiteral("#403d52");
        m_textPrimary     = QStringLiteral("#e0def4");
        m_textSecondary   = QStringLiteral("#908caa");
        m_accentColor     = QStringLiteral("#ebbcba");
        m_userBubbleColor = QStringLiteral("#c4a7e7");
    }
    else if (themeName.contains("Gruvbox", Qt::CaseInsensitive)) {
        m_currentTheme    = QStringLiteral("Gruvbox Dark");
        m_bgDarkest       = QStringLiteral("#1d2021");
        m_bgSidebar       = QStringLiteral("#282828");
        m_bgBase          = QStringLiteral("#32302f");
        m_bgSurface       = QStringLiteral("#3c3836");
        m_borderColor     = QStringLiteral("#504945");
        m_textPrimary     = QStringLiteral("#ebdbb2");
        m_textSecondary   = QStringLiteral("#bdae93");
        m_accentColor     = QStringLiteral("#fe8019");
        m_userBubbleColor = QStringLiteral("#8ec07c");
    }
    else if (themeName.contains("Nord", Qt::CaseInsensitive)) {
        m_currentTheme    = QStringLiteral("Nord Polar");
        m_bgDarkest       = QStringLiteral("#242933");
        m_bgSidebar       = QStringLiteral("#2e3440");
        m_bgBase          = QStringLiteral("#3b4252");
        m_bgSurface       = QStringLiteral("#434c5e");
        m_borderColor     = QStringLiteral("#4c566a");
        m_textPrimary     = QStringLiteral("#eceff4");
        m_textSecondary   = QStringLiteral("#d8dee9");
        m_accentColor     = QStringLiteral("#88c0d0");
        m_userBubbleColor = QStringLiteral("#81a1c1");
    }
    else {
        m_currentTheme    = QStringLiteral("Catppuccin Mocha");
        m_bgDarkest       = QStringLiteral("#11111b");
        m_bgSidebar       = QStringLiteral("#181825");
        m_bgBase          = QStringLiteral("#1e1e2e");
        m_bgSurface       = QStringLiteral("#313244");
        m_borderColor     = QStringLiteral("#45475a");
        m_textPrimary     = QStringLiteral("#cdd6f4");
        m_textSecondary   = QStringLiteral("#a6adc8");
        m_accentColor     = QStringLiteral("#cba6f7");
        m_userBubbleColor = QStringLiteral("#89b4fa");
    }
}

void ThemeManager::setTheme(const QString &themeName) {
    applyPaletteForTheme(themeName);
    emit themeChanged();
    saveSettings();
}

void ThemeManager::resetToDefault() {
    applyPaletteForTheme(QStringLiteral("Catppuccin Mocha"));
    m_fontFamily     = QStringLiteral("Inter");
    m_monoFontFamily = QStringLiteral("JetBrains Mono");
    m_baseFontSize   = 13;
    emit themeChanged();
    emit fontChanged();
    saveSettings();
}

void ThemeManager::setBgDarkest(const QString &c)       { if (m_bgDarkest != c)       { m_bgDarkest = c;       emit themeChanged(); saveSettings(); } }
void ThemeManager::setBgSidebar(const QString &c)       { if (m_bgSidebar != c)       { m_bgSidebar = c;       emit themeChanged(); saveSettings(); } }
void ThemeManager::setBgBase(const QString &c)          { if (m_bgBase != c)          { m_bgBase = c;          emit themeChanged(); saveSettings(); } }
void ThemeManager::setBgSurface(const QString &c)       { if (m_bgSurface != c)       { m_bgSurface = c;       emit themeChanged(); saveSettings(); } }
void ThemeManager::setBorderColor(const QString &c)     { if (m_borderColor != c)     { m_borderColor = c;     emit themeChanged(); saveSettings(); } }
void ThemeManager::setTextPrimary(const QString &c)     { if (m_textPrimary != c)     { m_textPrimary = c;     emit themeChanged(); saveSettings(); } }
void ThemeManager::setTextSecondary(const QString &c)   { if (m_textSecondary != c)   { m_textSecondary = c;   emit themeChanged(); saveSettings(); } }
void ThemeManager::setAccentColor(const QString &c)     { if (m_accentColor != c)     { m_accentColor = c;     emit themeChanged(); saveSettings(); } }
void ThemeManager::setUserBubbleColor(const QString &c) { if (m_userBubbleColor != c) { m_userBubbleColor = c; emit themeChanged(); saveSettings(); } }

void ThemeManager::setFontFamily(const QString &family) {
    if (!family.trimmed().isEmpty() && m_fontFamily != family.trimmed()) {
        m_fontFamily = family.trimmed();
        emit themeChanged();
        emit fontChanged();
        saveSettings();
    }
}

void ThemeManager::setMonoFontFamily(const QString &family) {
    if (!family.trimmed().isEmpty() && m_monoFontFamily != family.trimmed()) {
        m_monoFontFamily = family.trimmed();
        emit themeChanged();
        emit fontChanged();
        saveSettings();
    }
}

void ThemeManager::setBaseFontSize(int pixelSize) {
    const int clamped = qBound(10, pixelSize, 22);
    if (m_baseFontSize != clamped) {
        m_baseFontSize = clamped;
        emit themeChanged();
        emit fontChanged();
        saveSettings();
    }
}

void ThemeManager::saveSettings() const {
    QSettings s("FronterMind", "Harness");
    s.setValue("ui/theme",           m_currentTheme);
    s.setValue("ui/bgDarkest",       m_bgDarkest);
    s.setValue("ui/bgSidebar",       m_bgSidebar);
    s.setValue("ui/bgBase",          m_bgBase);
    s.setValue("ui/bgSurface",       m_bgSurface);
    s.setValue("ui/borderColor",     m_borderColor);
    s.setValue("ui/textPrimary",     m_textPrimary);
    s.setValue("ui/textSecondary",   m_textSecondary);
    s.setValue("ui/accentColor",     m_accentColor);
    s.setValue("ui/userBubbleColor", m_userBubbleColor);
    s.setValue("ui/fontFamily",      m_fontFamily);
    s.setValue("ui/monoFontFamily",  m_monoFontFamily);
    s.setValue("ui/baseFontSize",    m_baseFontSize);
}

void ThemeManager::loadSettings() {
    QSettings s("FronterMind", "Harness");
    const QString savedTheme = s.value("ui/theme", "Catppuccin Mocha").toString();
    applyPaletteForTheme(savedTheme);

    m_bgDarkest       = s.value("ui/bgDarkest",       m_bgDarkest).toString();
    m_bgSidebar       = s.value("ui/bgSidebar",       m_bgSidebar).toString();
    m_bgBase          = s.value("ui/bgBase",          m_bgBase).toString();
    m_bgSurface       = s.value("ui/bgSurface",       m_bgSurface).toString();
    m_borderColor     = s.value("ui/borderColor",     m_borderColor).toString();
    m_textPrimary     = s.value("ui/textPrimary",     m_textPrimary).toString();
    m_textSecondary   = s.value("ui/textSecondary",   m_textSecondary).toString();
    m_accentColor     = s.value("ui/accentColor",     m_accentColor).toString();
    m_userBubbleColor = s.value("ui/userBubbleColor", m_userBubbleColor).toString();

    m_fontFamily      = s.value("ui/fontFamily",      "Inter").toString();
    m_monoFontFamily  = s.value("ui/monoFontFamily",  "JetBrains Mono").toString();
    m_baseFontSize    = s.value("ui/baseFontSize",    13).toInt();
}
