#include "asrtext.h"

namespace YueText {

QString parseAsr(const QString &raw) {
    const QString tag = QStringLiteral("<asr_text>");
    const int at = raw.indexOf(tag);
    if (at < 0)
        return raw.trimmed();
    return raw.mid(at + tag.size()).trimmed();
}

bool longEnough(double seconds) {
    return seconds >= 0.4;
}

}
