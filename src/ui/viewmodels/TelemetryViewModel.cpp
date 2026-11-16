// ============================================================================
// ARCHIVO: src/ui/viewmodels/TelemetryViewModel.cpp
// ============================================================================
#include "TelemetryViewModel.h"
#include <QTimer>

TelemetryViewModel::TelemetryViewModel(QObject *parent)
    : QObject(parent)
    , m_systemMonitor(SystemMonitor::create())
{
    auto *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this]() {
        m_cpuUsage = m_systemMonitor->getCpuUsage();
        m_ramUsage = m_systemMonitor->getRamUsage();
        m_vramUsage = m_systemMonitor->getVramUsage();
        m_appMemory = m_systemMonitor->getAppMemory();
        emit telemetryChanged();
    });
    timer->start(1000);
}

TelemetryViewModel::~TelemetryViewModel() {
    delete m_systemMonitor;
    m_systemMonitor = nullptr;
}
