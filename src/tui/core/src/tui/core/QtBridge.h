#pragma once

#include "TuiSession.h"

#include <QCoreApplication>
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>

namespace fm::tui {

class QtBridge {
public:
    explicit QtBridge(TuiSession& session);
    ~QtBridge();

    void start();
    void stop();

    // Envía el prompt al hilo de Qt (FrontCore)
    void submitPrompt(const std::string& prompt);
    void abortGeneration();

private:
    TuiSession& session_;
    std::thread qt_thread_;
    std::mutex init_mutex_;
    std::condition_variable init_cv_;
    QCoreApplication* qt_app_ = nullptr;
    bool started_ = false;
};

} // namespace fm::tui
