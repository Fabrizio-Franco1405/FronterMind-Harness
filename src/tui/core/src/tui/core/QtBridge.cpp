#include "QtBridge.h"

#include <QMetaObject>
#include <QTimer>

namespace fm::tui {

QtBridge::QtBridge(TuiSession& session)
    : session_(session) {}

QtBridge::~QtBridge() {
    stop();
}

void QtBridge::start() {
    qt_thread_ = std::thread([this]() {
        int fake_argc = 1;
        char app_name[] = "frontermind";
        char* fake_argv[] = {app_name, nullptr};

        QCoreApplication app(fake_argc, fake_argv);

        // Aquí instanciaremos AgentEngine y EngineManager dentro del hilo de Qt
        // para que sus QNetworkAccessManager y QProcess vivan en este event loop.

        {
            std::lock_guard<std::mutex> lock(init_mutex_);
            qt_app_ = &app;
            started_ = true;
        }
        init_cv_.notify_one();

        app.exec();

        {
            std::lock_guard<std::mutex> lock(init_mutex_);
            qt_app_ = nullptr;
        }
    });

    std::unique_lock<std::mutex> lock(init_mutex_);
    init_cv_.wait(lock, [this]() { return started_; });
}

void QtBridge::stop() {
    {
        std::lock_guard<std::mutex> lock(init_mutex_);
        if (qt_app_) {
            QMetaObject::invokeMethod(qt_app_, "quit", Qt::QueuedConnection);
        }
    }
    if (qt_thread_.joinable()) {
        qt_thread_.join();
    }
}

void QtBridge::submitPrompt(const std::string& prompt) {
    std::lock_guard<std::mutex> lock(init_mutex_);
    if (!qt_app_) return;

    session_.setGenerating(true);

    // Despacho asíncrono al event loop de Qt (listo para enchufar AgentEngine)
    QMetaObject::invokeMethod(qt_app_, [this, prompt]() {
        // Simulación temporal hasta conectar los métodos de AgentEngine.h
        QTimer::singleShot(150, [this, prompt]() {
            session_.addMessage(
                MessageRole::Assistant,
                "frontermind",
                "[QtBridge activo] Prompt recibido en hilo de FrontCore: \"" + prompt + "\"");
            session_.setGenerating(false);
        });
    }, Qt::QueuedConnection);
}

void QtBridge::abortGeneration() {
    session_.setGenerating(false);
    session_.addMessage(MessageRole::System, "system", "Generación detenida por el usuario.");
}

} // namespace fm::tui
