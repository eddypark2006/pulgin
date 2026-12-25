#pragma once

#include <array>
#include <utility>
#include <vector>
#include "Dsp.h"

namespace PD
{
    struct Preset
    {
        const char* category;   // "grit", "safe", "near"
        const char* nameKo;
        const char* nameEn;
        const char* descKo;
        const char* descEn;
        int mode;               // 0 Random, 1 Draw
        int bars;               // 1, 2, 4, 8, 16
        std::vector<std::array<float, 3>> points;            // {박, 값, 구간 모양 0 Smooth / 1 Linear / 2 Step}
        std::vector<std::pair<const char*, float>> values;   // 기본값에서 바뀌는 파라미터
        const char* cellPattern = nullptr;                  // 찹 칸 패턴
        std::vector<CellOverride> cellOver = {};
    };

    const std::vector<Preset>& getPresets();
}
