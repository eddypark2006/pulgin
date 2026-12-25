#pragma once

#include <juce_core/juce_core.h>

// 한국어 / English 화면 문구
namespace PD
{
    bool isEnglish() noexcept;
    void setEnglish (bool) noexcept;
    juce::String tr (const char* key);
    inline juce::String T (const char* ko, const char* en) { return juce::String::fromUTF8 (isEnglish() ? en : ko); }
}
