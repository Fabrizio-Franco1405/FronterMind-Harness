#pragma once

#include "QtBridge.h"
#include "TuiSession.h"

namespace fm::tui {

class TuiApp {
public:
    TuiApp(TuiSession& session, QtBridge& bridge);

    // Entra en Alternate Screen Buffer (limpia terminal) y retorna al cerrar
    void run();

private:
    TuiSession& session_;
    QtBridge& bridge_;
};

} // namespace fm::tui
