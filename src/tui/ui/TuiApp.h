#pragma once

#include "IBackend.h"
#include "ModelStore.h"
#include "TuiSession.h"

namespace fm::tui {

class TuiApp {
public:
    TuiApp(TuiSession& session, IBackend& backend, ModelStore& store);
    void run();

private:
    TuiSession& session_;
    IBackend& backend_;
    ModelStore& store_;
};

} // namespace fm::tui
