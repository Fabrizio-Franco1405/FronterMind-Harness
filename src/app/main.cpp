// ============================================================================
// ARCHIVO: src/app/main.cpp
// RESPONSABILIDAD: Punto de entrada, ensamblaje MVVM (Dependency Injection)
// e inicialización de la ventana principal.
// ============================================================================
#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QIcon>
#include <QWindow>
#include <oclero/qlementine/icons/QlementineIcons.hpp>

// --- SECCIÓN 1: NÚCLEO Y VIEWMODELS DE PRESENTACIÓN ---
#include "agent/AgentEngine.h"
#include "viewmodels/EngineViewModel.h"
#include "viewmodels/ChatViewModel.h"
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
    // --- SECCIÓN 2: ESTILO VISUAL UNIFICADO Y APLICACIÓN NATIVA ---
    QQuickStyle::setStyle("Basic");
    oclero::qlementine::icons::initializeIconTheme();

    QApplication app(argc, argv);
    app.setWindowIcon(QIcon(":/assets/logo.png"));

    // --- SECCIÓN 3: INSTANCIACIÓN DEL CORE Y VIEWMODELS (PATRÓN MVVM) ---
    AgentEngine agentEngine;

    EngineViewModel    engineVM(&agentEngine);
    ChatViewModel      chatVM(&agentEngine, &engineVM);
    McpViewModel       mcpVM(&agentEngine);
    TelemetryViewModel telemetryVM;
    ThemeManager       themeManager;
    UpdateViewModel    updateVM;
    BackendFacade      backendFacade(&engineVM, &chatVM, &mcpVM, &telemetryVM);

    QObject::connect(&mcpVM, &McpViewModel::mcpError,
                     &chatVM, &ChatViewModel::appendSystemMessage);

    // --- SECCIÓN 4: REGISTRO EN EL CONTEXTO QML ---
    QQmlApplicationEngine engine;
    engine.addImageProvider("icon", new IconImageProvider());

    QQmlContext *ctx = engine.rootContext();
    ctx->setContextProperty("backend",     &backendFacade);
    ctx->setContextProperty("engineVM",    &engineVM);
    ctx->setContextProperty("chatVM",      &chatVM);
    ctx->setContextProperty("mcpVM",       &mcpVM);
    ctx->setContextProperty("telemetryVM", &telemetryVM);
    ctx->setContextProperty("theme",       &themeManager);
    ctx->setContextProperty("updateVM",    &updateVM);

    // Comprobación silenciosa de actualizaciones en GitHub al iniciar
    updateVM.checkForUpdates();

    // --- SECCIÓN 5: CARGA DE LA INTERFAZ PRINCIPAL ---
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
