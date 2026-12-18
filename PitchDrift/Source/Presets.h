#pragma once

#include <array>
#include <utility>
#include <vector>

namespace PD
{
    struct Preset
    {
        const char* category;
        const char* name;
        const char* description;
        int mode;        // 0 Random, 1 Draw
        int bars;        // 1, 2, 4
        int defaultShape; // 0 Smooth, 1 Linear, 2 Step
        std::vector<std::array<float, 3>> points; // {박, 값, 구간 모양(-1이면 기본)}
        std::vector<std::pair<const char*, float>> values;
    };

    const std::vector<Preset>& getPresets();
    const std::vector<std::pair<const char*, float>>& defaultValues();
}
