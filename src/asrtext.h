#pragma once

#include <QString>

// Qwen3-ASR answers "language Cantonese<asr_text>…". The transcript is the
// part after the tag. Anything without the tag is returned as-is.
namespace YueText {
QString parseAsr(const QString &raw);
bool longEnough(double seconds);
}
