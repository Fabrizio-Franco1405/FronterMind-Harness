#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QIcon>
#include <QWindow>
#include <oclero/qlementine/icons/QlementineIcons.hpp>

#include "agent/AgentEngine.h"
#include "viewmodels/EngineViewModel.h"
#include "viewmodels/ChatViewModel.h"
#include "viewmodels/HubViewModel.h"
#include "viewmodels/I18nManager.h"
#include "viewmodels/McpViewModel.h"
#include "viewmodels/TelemetryViewModel.h"
#include "viewmodels/ThemeManager.h"
#include "viewmodels/IconImageProvider.h"
#include "viewmodels/BackendFacade.h"
#include "viewmodels/UpdateViewModel.h"

#ifdef _WIN32
#include <windows.h>
#include <dwmapi.h>
#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#endif

int main(int argc, char *argv[])
{
    QQuickStyle::setStyle("Basic");
    oclero::qlementine::icons::initializeIconTheme();

    QApplication app(argc, argv);
    app.setWindowIcon(QIcon(":/assets/logo.png"));

    AgentEngine agentEngine;

    EngineViewModel    engineVM(&agentEngine);
    ChatViewModel      chatVM(&agentEngine, &engineVM);
    HubViewModel       hubVM;
    I18nManager        i18nManager;
    McpViewModel       mcpVM(&agentEngine);
    TelemetryViewModel telemetryVM;
    ThemeManager       themeManager;
    UpdateViewModel    updateVM;
    BackendFacade      backendFacade(&engineVM, &chatVM, &mcpVM, &telemetryVM);

    QObject::connect(&mcpVM, &McpViewModel::mcpError,
                     &chatVM, &ChatViewModel::appendSystemMessage);
    QObject::connect(&hubVM, &HubViewModel::modelInstalled,
                     &engineVM, [&engineVM](const QString &, const QString &filename, const QString &localPath) {
                         engineVM.syncAppModels();
                     });

    QQmlApplicationEngine engine;
    engine.addImageProvider("icon", new IconImageProvider());

    QQmlContext *ctx = engine.rootContext();
    ctx->setContextProperty("backend",     &backendFacade);
    ctx->setContextProperty("engineVM",    &engineVM);
    ctx->setContextProperty("chatVM",      &chatVM);
    ctx->setContextProperty("hubVM",       &hubVM);
    ctx->setContextProperty("i18n",        &i18nManager);
    ctx->setContextProperty("mcpVM",       &mcpVM);
    ctx->setContextProperty("telemetryVM", &telemetryVM);
    ctx->setContextProperty("theme",       &themeManager);
    ctx->setContextProperty("updateVM",    &updateVM);

    updateVM.checkForUpdates();

    engine.addImportPath(":/qt/qml/");
    engine.loadFromModule("FronterMind.UI", "Main");

    if (engine.rootObjects().isEmpty())
        return -1;

#ifdef _WIN32
    if (auto *window = qobject_cast<QWindow *>(engine.rootObjects().first())) {
        HWND hwnd = reinterpret_cast<HWND>(window->winId());
        BOOL useDarkMode = TRUE;
        DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &useDarkMode, sizeof(useDarkMode));
    }
#endif

    return app.exec();
}
