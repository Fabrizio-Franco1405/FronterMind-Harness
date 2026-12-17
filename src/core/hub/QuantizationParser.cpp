#include "QuantizationParser.h"
#include <QRegularExpression>
#include <QHash>

namespace fm::hub {

QuantInfo QuantizationParser::parse(const QString &filename) {
    static const QRegularExpression re(
        QStringLiteral(R"((IQ[1-4]_[A-Z0-9]+|Q[2-8]_[0-9A-Z_]+|BF16|F16|FP16|F32|FP32))"),
        QRegularExpression::CaseInsensitiveOption
    );

    const auto match = re.match(filename);
    if (!match.hasMatch()) {
        return {QStringLiteral("GGUF"), QStringLiteral("--"), 99.0};
    }

    const QString tag = match.captured(1).toUpper();

    static const QHash<QString, double> bitMap = {
        {"IQ1_S", 1.56}, {"IQ1_M", 1.75},
        {"IQ2_XXS", 2.06}, {"IQ2_XS", 2.31}, {"IQ2_S", 2.50}, {"IQ2_M", 2.70},
        {"Q2_K", 2.63}, {"Q2_K_S", 2.50}, {"Q2_K_XL", 2.75},
        {"IQ3_XXS", 3.06}, {"IQ3_XS", 3.30}, {"IQ3_S", 3.44}, {"IQ3_M", 3.66},
        {"Q3_K_S", 3.50}, {"Q3_K_M", 3.91}, {"Q3_K_L", 4.27}, {"Q3_K_XL", 4.10},
        {"IQ4_XS", 4.25}, {"IQ4_NL", 4.50},
        {"Q4_0", 4.50}, {"Q4_1", 5.00}, {"Q4_K_S", 4.58}, {"Q4_K_M", 4.85}, {"Q4_K_XL", 4.95},
        {"Q5_0", 5.50}, {"Q5_1", 6.00}, {"Q5_K_S", 5.54}, {"Q5_K_M", 5.69}, {"Q5_K_XL", 5.80},
        {"Q6_K", 6.56}, {"Q6_K_XL", 6.70},
        {"Q8_0", 8.50}, {"Q8_K_XL", 8.60},
        {"BF16", 16.0}, {"F16", 16.0}, {"FP16", 16.0},
        {"F32", 32.0}, {"FP32", 32.0}
    };

    double bpw = bitMap.value(tag, 99.0);
    if (bpw >= 99.0) {
        if (tag.startsWith("IQ1")) bpw = 1.8;
        else if (tag.startsWith("IQ2") || tag.startsWith("Q2")) bpw = 2.8;
        else if (tag.startsWith("IQ3") || tag.startsWith("Q3")) bpw = 3.8;
        else if (tag.startsWith("IQ4") || tag.startsWith("Q4")) bpw = 4.8;
        else if (tag.startsWith("Q5")) bpw = 5.8;
        else if (tag.startsWith("Q6")) bpw = 6.6;
        else if (tag.startsWith("Q8")) bpw = 8.5;
    }

    QString label = QStringLiteral("--");
    if (tag.startsWith("IQ1")) label = QStringLiteral("1-bit");
    else if (tag.startsWith("IQ2") || tag.startsWith("Q2")) label = QStringLiteral("2-bit");
    else if (tag.startsWith("IQ3") || tag.startsWith("Q3")) label = QStringLiteral("3-bit");
    else if (tag.startsWith("IQ4") || tag.startsWith("Q4")) label = QStringLiteral("4-bit");
    else if (tag.startsWith("Q5")) label = QStringLiteral("5-bit");
    else if (tag.startsWith("Q6")) label = QStringLiteral("6-bit");
    else if (tag.startsWith("Q8")) label = QStringLiteral("8-bit");
    else if (tag.contains("16")) label = QStringLiteral("16-bit");
    else if (tag.contains("32")) label = QStringLiteral("32-bit");

    return {tag, label, bpw};
}

qint64 QuantizationParser::estimateVramBytes(qint64 fileSizeBytes) {
    if (fileSizeBytes <= 0) return 0;
    constexpr qint64 kvOverhead = 512LL * 1024LL * 1024LL;
    return static_cast<qint64>(fileSizeBytes * 1.15) + kvOverhead;
}

} // namespace fm::hub
