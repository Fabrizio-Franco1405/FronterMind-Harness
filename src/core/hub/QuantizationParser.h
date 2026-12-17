#pragma once

#include <QString>
#include <QtTypes>

namespace fm::hub {

struct QuantInfo {
    QString tag;
    QString bitsLabel;
    double bitsPerWeight = 99.0;
};

class QuantizationParser {
public:
    static QuantInfo parse(const QString &filename);
    static qint64 estimateVramBytes(qint64 fileSizeBytes);
};

} // namespace fm::hub
