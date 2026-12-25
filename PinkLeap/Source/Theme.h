#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// 레트로(핑크 HUD) / 모던(검정·핑크) 테마
namespace PD
{
    struct Theme
    {
        bool retro = true;
        juce::Colour backdrop, panel, edge, shadow, ink, sub, accent, deep, berry, soft, softer, lcdBg, lcdInk,
                     plot, grid1, grid2, grid3, dark, knobOff, segBg, btnBg, btnEdge, btnInk, onInk;
    };

    const Theme& theme();
    void setRetro (bool retro);
    bool isRetro();

    juce::Font fontUi (float size, bool bold = false);   // 본문 (레트로: 도트 한글, 모던: 시스템 고딕)
    juce::Font fontPixel (float size);                   // 도트 영문 (Press Start 2P)
    juce::Font fontLogo (float size);                    // 모던 테마 로고 (Unbounded SemiBold)
    juce::Font fontNum (float size);                     // 숫자 (레트로: 도트, 모던: Space Grotesk)

    void drawBackdrop (juce::Graphics&, juce::Rectangle<int>);
    void drawPanel (juce::Graphics&, juce::Rectangle<float>, bool inner = false);
    void drawKnobGraphic (juce::Graphics&, juce::Rectangle<float>, float frac, bool bipolar);
    void drawButtonShape (juce::Graphics&, juce::Rectangle<float>, bool on, bool hover);
    void drawPixelStar (juce::Graphics&, juce::Rectangle<float>, bool on);
}
