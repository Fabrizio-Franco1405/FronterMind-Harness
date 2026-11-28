// ============================================================================
// ARCHIVO: src/ui/viewmodels/TelemetryViewModel.h
// RESPONSABILIDAD ÚNICA (SRP): Muestreo periódico de CPU, RAM, VRAM y memoria
// del proceso mediante SystemMonitor.
// ============================================================================
#pragma once

#include <QObject>
#include <QString>
#include "SystemMonitor.h"

class TelemetryViewModel : public QObject {
    Q_OBJECT

    Q_PROPERTY(QString cpuUsage READ cpuUsage NOTIFY telemetryChanged)
    Q_PROPERTY(QString ramUsage READ ramUsage NOTIFY telemetryChanged)
    Q_PROPERTY(QString vramUsage READ vramUsage NOTIFY telemetryChanged)
    Q_PROPERTY(QString appMemory READ appMemory NOTIFY telemetryChanged)

public:
    explicit TelemetryViewModel(QObject *parent = nullptr);
    ~TelemetryViewModel() override;

    QString cpuUsage() const { return m_cpuUsage; }
    QString ramUsage() const { return m_ramUsage; }
    QString vramUsage() const { return m_vramUsage; }
    QString appMemory() const { return m_appMemory; }

signals:
    void telemetryChanged();

private:
    SystemMonitor *m_systemMonitor = nullptr;
    QString m_cpuUsage = QStringLiteral("0%");
    QString m_ramUsage = QStringLiteral("0 / 0 GB");
    QString m_vramUsage = QStringLiteral("0 / 0 MB");
    QString m_appMemory = QStringLiteral("0 MB");
};
