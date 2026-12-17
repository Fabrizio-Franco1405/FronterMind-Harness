#include "QtBridge.h"
#include "AgentEngine.h"
#include "EngineManager.h"

#include <QMetaObject>
#include <QProcess>
#include <QString>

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
        AgentEngine engine;
        EngineManager engineManager;

        // Configurar workspace y URL iniciales desde la sesión
        auto initial_stats = session_.snapshotStats();
        engine.setWorkspaceDir(QString::fromStdString(initial_stats.workspace));
        engine.setServerUrl(QString::fromStdString(initial_stats.server_url));

        // --- Señales de EngineManager (motor local) ---
        QObject::connect(&engineManager, &EngineManager::runningChanged, &app, [this, &engineManager]() {
            bool running = engineManager.isRunning();
            session_.setEngineRunning(running);
            session_.addMessage(
                MessageRole::System,
                "Engine",
                running ? "Motor local encendido y escuchando." : "Motor local detenido."
            );
        });

        QObject::connect(&engineManager, &EngineManager::serverError, &app, [this](const QString& err) {
            session_.addMessage(MessageRole::System, "Error", err.toStdString(), true);
        });

        // --- Señales reactivas de AgentEngine hacia TuiSession ---
        QObject::connect(&engine, &AgentEngine::startedGenerating, &app, [this]() {
            session_.setGenerating(true);
        });

        QObject::connect(&engine, &AgentEngine::streamChunkReceived, &app, [this](const QString& partial) {
            session_.updateLastAssistant(partial.toStdString());
        });

        QObject::connect(&engine, &AgentEngine::messageReceived, &app, [this](const QString& response) {
            session_.updateLastAssistant(response.toStdString());
        });

        QObject::connect(&engine, &AgentEngine::toolActionLogged, &app,
            [this](const QString& toolName, const QString& targetSummary, const QString& resultPreview, bool isError) {
                std::string text = targetSummary.toStdString();
                if (!resultPreview.isEmpty()) {
                    text += "\n  → " + resultPreview.toStdString();
                }
                session_.addMessage(MessageRole::Tool, toolName.toStdString(), std::move(text), isError);
            });

        QObject::connect(&engine, &AgentEngine::tokensUpdated, &app,
            [this](int promptTok, int compTok, int totalTok) {
                session_.updateTokens(promptTok, compTok, totalTok);
            });

        QObject::connect(&engine, &AgentEngine::errorOccurred, &app, [this](const QString& err) {
            session_.addMessage(MessageRole::System, "Error", err.toStdString(), true);
        });

        QObject::connect(&engine, &AgentEngine::finishedGenerating, &app, [this]() {
            session_.setGenerating(false);
        });

        {
            std::lock_guard<std::mutex> lock(init_mutex_);
            qt_app_ = &app;
            engine_ = &engine;
            engine_manager_ = &engineManager;
            started_ = true;
        }
        init_cv_.notify_one();

        app.exec();

        {
            std::lock_guard<std::mutex> lock(init_mutex_);
            engine_manager_ = nullptr;
            engine_ = nullptr;
            qt_app_ = nullptr;
        }
    });

    std::unique_lock<std::mutex> lock(init_mutex_);
    init_cv_.wait(lock, [this]() { return started_; });
}

void QtBridge::stop() {
    {
        std::lock_guard<std::mutex> lock(init_mutex_);
        if (engine_) {
            QMetaObject::invokeMethod(engine_, &AgentEngine::stopGeneration, Qt::QueuedConnection);
        }
        if (engine_manager_) {
            QMetaObject::invokeMethod(engine_manager_, &EngineManager::stopServer, Qt::QueuedConnection);
        }
        if (qt_app_) {
            QMetaObject::invokeMethod(qt_app_, "quit", Qt::QueuedConnection);
        }
    }
    if (qt_thread_.joinable()) {
        qt_thread_.join();
    }
}

void QtBridge::submitPrompt(const std::string& model, const std::string& prompt) {
    std::lock_guard<std::mutex> lock(init_mutex_);
    if (!engine_) return;

    QString qModel = QString::fromStdString(model);
    QString qPrompt = QString::fromStdString(prompt);

    QMetaObject::invokeMethod(engine_, [eng = engine_, qModel, qPrompt]() {
        eng->sendMessage(qModel, qPrompt);
    }, Qt::QueuedConnection);
}

void QtBridge::abortGeneration() {
    std::lock_guard<std::mutex> lock(init_mutex_);
    if (!engine_) return;

    QMetaObject::invokeMethod(engine_, [eng = engine_]() {
        eng->stopGeneration();
    }, Qt::QueuedConnection);
}

void QtBridge::clearMemory() {
    std::lock_guard<std::mutex> lock(init_mutex_);
    if (!engine_) return;

    QMetaObject::invokeMethod(engine_, [eng = engine_]() {
        eng->clearMemory();
    }, Qt::QueuedConnection);
}

void QtBridge::setServerUrl(const std::string& url) {
    std::lock_guard<std::mutex> lock(init_mutex_);
    if (!engine_) return;

    QString qUrl = QString::fromStdString(url);
    QMetaObject::invokeMethod(engine_, [eng = engine_, qUrl]() {
        eng->setServerUrl(qUrl);
        eng->resetModelCapabilities();
    }, Qt::QueuedConnection);
}

void QtBridge::setWorkspaceDir(const std::string& dir) {
    std::lock_guard<std::mutex> lock(init_mutex_);
    if (!engine_) return;

    QString qDir = QString::fromStdString(dir);
    QMetaObject::invokeMethod(engine_, [eng = engine_, qDir]() {
        eng->setWorkspaceDir(qDir);
    }, Qt::QueuedConnection);
}

void QtBridge::setApiKey(const std::string& api_key) {
    std::lock_guard<std::mutex> lock(init_mutex_);
    if (!engine_) return;

    QString qKey = QString::fromStdString(api_key);
    QMetaObject::invokeMethod(engine_, [eng = engine_, qKey]() {
        eng->setApiKey(qKey);
    }, Qt::QueuedConnection);
}

void QtBridge::startEngine(const std::string& binary_path, const std::string& args) {
    std::lock_guard<std::mutex> lock(init_mutex_);
    if (!engine_manager_) return;

    QString qBin = QString::fromStdString(binary_path);
    QStringList qArgs = QProcess::splitCommand(QString::fromStdString(args));

    QMetaObject::invokeMethod(engine_manager_, [mgr = engine_manager_, qBin, qArgs]() {
        mgr->startServerCustom(qBin, qArgs);
    }, Qt::QueuedConnection);
}

void QtBridge::stopEngine() {
    std::lock_guard<std::mutex> lock(init_mutex_);
    if (!engine_manager_) return;

    QMetaObject::invokeMethod(engine_manager_, [mgr = engine_manager_]() {
        mgr->stopServer();
    }, Qt::QueuedConnection);
}

} // namespace fm::tui
