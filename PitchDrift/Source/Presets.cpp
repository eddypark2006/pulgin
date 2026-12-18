#include "Presets.h"
#include "PluginProcessor.h"

namespace PD
{
    const std::vector<std::pair<const char*, float>>& defaultValues()
    {
        static const std::vector<std::pair<const char*, float>> d {
            { ID::rAmount, 1.5f }, { ID::rSpeed, 4.0f }, { ID::rSmooth, 70.0f }, { ID::rMix, 100.0f },
            { ID::dAmount, 100.0f }, { ID::dGlide, 30.0f }, { ID::dMix, 100.0f },
            { ID::chaos, 0.0f }, { ID::spike, 0.0f },
            { ID::transpose, 0.0f }, { ID::direction, 0.0f },
            { ID::dlyWet, 0.0f }, { ID::dlySpeed, 3.0f }, { ID::dlyTime, 15.0f },
            { ID::xover, 250.0f }, { ID::crush, 0.0f },
            { ID::loVol, 100.0f }, { ID::loShape, 0.0f }, { ID::loRamt, 0.0f }, { ID::loRspd, 4.0f },
            { ID::hiVol, 100.0f }, { ID::hiShape, 0.0f }, { ID::hiRamt, 0.0f }, { ID::hiRspd, 4.0f },
        };
        return d;
    }

    const std::vector<Preset>& getPresets()
    {
        using namespace ID;
        constexpr int R = 0, D = 1;
        constexpr float S = 0, L = 1, T = 2, X = -1; // Smooth, Linear, sTep, 기본

        static const std::vector<Preset> presets {
            //================================================================ 불규칙
            { "불규칙", "말더듬 드리프트", "멈칫했다가 갑자기 몰아서 흔들리고, 또 멈춰요. 박자와 상관없이 제멋대로.",
              R, 1, 0, { {0,1,X}, {4,1,X} },
              { {rAmount,1.5f},{rSpeed,7},{rSmooth,20},{chaos,80},{spike,30},
                {loShape,20},{loRamt,50},{loRspd,5},{hiShape,20},{hiRamt,60},{hiRspd,7},
                {dlyWet,40},{dlySpeed,6},{dlyTime,15} } },
            { "불규칙", "고장 난 VHS", "느리게 늘어지다가 불규칙하게 걸리고 튀어요. 낡은 비디오테이프 같은 흔들림.",
              R, 2, 0, { {0,1,X}, {8,1,X} },
              { {rAmount,0.7f},{rSpeed,3},{rSmooth,85},{chaos,70},{spike,15},
                {crush,15},{hiShape,20},{hiRamt,70},{hiRspd,3},{dlyWet,70},{dlySpeed,2},{dlyTime,35} } },
            { "불규칙", "신호 끊김", "불규칙한 간격으로 음정이 툭툭 끊기듯 바뀌고 가끔 크게 튀어요.",
              R, 1, 2, { {0,1,X}, {4,1,X} },
              { {rAmount,3},{rSpeed,9},{rSmooth,0},{chaos,100},{spike,50},
                {crush,40},{loShape,20},{loRamt,60},{loRspd,5},{hiShape,30},{hiRamt,100},{hiRspd,13} } },
            { "불규칙", "술 취한 로봇", "3반음 내리고 비틀비틀 예측할 수 없게 흔들려요. 무겁고 기계적인 질감.",
              R, 2, 0, { {0,1,X}, {8,1,X} },
              { {rAmount,4},{rSpeed,4},{rSmooth,40},{chaos,90},{spike,20},{transpose,-3},
                {loVol,110},{loShape,40},{loRamt,80},{loRspd,4},{hiShape,25},{hiRamt,50},{hiRspd,6},
                {dlyWet,50},{dlySpeed,4},{dlyTime,25} } },
            { "불규칙", "가끔 튀는", "평소엔 거의 잔잔한데 가끔 예고 없이 음정이 크게 튀어요. 놀라게 하는 포인트로.",
              R, 2, 0, { {0,1,X}, {8,1,X} },
              { {rAmount,0.5f},{rSpeed,2},{rSmooth,90},{chaos,60},{spike,70},
                {dlyWet,20},{dlySpeed,2},{dlyTime,12} } },
            { "불규칙", "잡음 폭풍", "마디 뒤로 갈수록 불규칙한 요동과 일그러짐이 폭풍처럼 커져요.",
              R, 1, 0, { {0,0.2f,X}, {3,1,L}, {4,1,X} },
              { {rAmount,6},{rSpeed,16},{rSmooth,10},{chaos,100},{spike,40},
                {crush,35},{loShape,50},{loRamt,100},{loRspd,12},{hiShape,50},{hiRamt,100},{hiRspd,16},
                {dlyWet,70},{dlySpeed,14},{dlyTime,30} } },

            //================================================================ 랜덤신스 스타일
            { "랜덤신스 스타일", "랜덤신스 클래식", "저음과 고음이 따로 무작위로 일그러지고 딜레이 타임이 흔들려요.",
              R, 1, 0, { {0,1,X}, {4,1,X} },
              { {rAmount,1.2f},{rSpeed,6},{rSmooth,60},{xover,220},
                {loVol,110},{loShape,45},{loRamt,70},{loRspd,6},{hiVol,90},{hiShape,30},{hiRamt,90},{hiRspd,11},
                {dlyWet,60},{dlySpeed,7},{dlyTime,20} } },
            { "랜덤신스 스타일", "베이스 그릿", "고음은 깨끗하게 두고 저음만 거칠게 요동쳐요. 808, 베이스 루프에.",
              R, 2, 0, { {0,1,X}, {8,1,X} },
              { {rAmount,0.4f},{rSpeed,2},{rSmooth,90},{xover,180},
                {loVol,120},{loShape,55},{loRamt,80},{loRspd,4},{hiVol,80},{hiShape,10},
                {dlyWet,20},{dlySpeed,2},{dlyTime,10} } },
            { "랜덤신스 스타일", "하이 스파클 글리치", "저음은 그대로, 고음만 빠르게 지글지글 튀어요. 벨, 리드, 하이햇 루프에.",
              R, 1, 2, { {0,1,X}, {4,1,X} },
              { {rAmount,0.8f},{rSpeed,10},{rSmooth,30},{xover,400},
                {hiVol,110},{hiShape,40},{hiRamt,100},{hiRspd,16},{dlyWet,50},{dlySpeed,12},{dlyTime,8} } },
            { "랜덤신스 스타일", "취한 테이프", "딜레이 타임이 크고 느리게 출렁여 음정이 술 취한 듯 늘어져요.",
              R, 2, 0, { {0,1,X}, {8,1,X} },
              { {rAmount,0.5f},{rSpeed,1},{rSmooth,100},
                {loShape,20},{loRamt,40},{loRspd,2},{hiShape,20},{hiRamt,40},{hiRspd,2},
                {dlyWet,80},{dlySpeed,1.5f},{dlyTime,40} } },
            { "랜덤신스 스타일", "망가진 라디오", "저음을 빼고 고음만 크게 일그러뜨린 뒤 비트크러시. 오래된 라디오 같은 질감.",
              R, 1, 0, { {0,1,X}, {4,1,X} },
              { {rAmount,0.6f},{rSpeed,5},{rSmooth,50},{xover,900},{crush,45},
                {loVol,60},{hiVol,120},{hiShape,70},{hiRamt,60},{hiRspd,8},
                {dlyWet,40},{dlySpeed,6},{dlyTime,15} } },
            { "랜덤신스 스타일", "숨쉬는 신스", "마디 가운데로 갈수록 흔들림이 커졌다가 다시 잦아들어요.",
              R, 1, 0, { {0,0.3f,X}, {2,1,X}, {4,0.3f,X} },
              { {rAmount,1},{rSpeed,2},{rSmooth,100},
                {loShape,20},{loRamt,100},{loRspd,0.8f},{hiShape,20},{hiRamt,100},{hiRspd,0.8f},
                {dlyWet,35},{dlySpeed,0.8f},{dlyTime,25} } },
            { "랜덤신스 스타일", "풀 카오스", "모든 랜덤 기능을 끝까지 올렸어요. 드롭 직전 한두 마디에만 짧게.",
              R, 1, 0, { {0,1,X}, {4,1,X} },
              { {rAmount,2.5f},{rSpeed,12},{rSmooth,20},{chaos,60},{spike,20},{crush,30},
                {loVol,110},{loShape,60},{loRamt,100},{loRspd,12},{hiShape,60},{hiRamt,100},{hiRspd,15},
                {dlyWet,90},{dlySpeed,14},{dlyTime,35} } },

            //================================================================ 힙합
            { "힙합", "로파이 테이프", "낡은 테이프처럼 아주 은은하게 늘어지는 음정. 키, 기타 루프에.",
              R, 2, 0, { {0,1,X}, {8,1,X} },
              { {rAmount,0.35f},{rSpeed,2},{rSmooth,100},{loShape,10},{hiShape,15},{hiVol,85},
                {dlyWet,25},{dlySpeed,1.5f},{dlyTime,12} } },
            { "힙합", "808 슬라이드", "3박까지 그대로 있다가 마지막 박에서 부드럽게 아래로 미끄러져요.",
              D, 1, 0, { {0,0,L}, {3,0,S}, {3.75f,-5,L}, {4,-5,X} },
              { {dAmount,100},{dGlide,60},{loShape,35},{loVol,115} } },
            { "힙합", "턴테이블 스톱", "마지막 박에서 판을 멈추듯 한 옥타브 아래로 떨어져요. 전환 구간에.",
              D, 1, 1, { {0,0,X}, {3,0,X}, {4,-12,X} },
              { {dAmount,100},{dGlide,0} } },

            //================================================================ 하이퍼팝
            { "하이퍼팝", "하이퍼 글리치", "빠르고 크게 툭툭 튀는 무작위 음정. 신스 리드, 보컬 촙에.",
              R, 1, 2, { {0,1,X}, {4,1,X} },
              { {rAmount,7},{rSpeed,14},{rSmooth,0},{crush,35},{hiShape,30},{hiRamt,60},{hiRspd,14} } },
            { "하이퍼팝", "옥타브 점프", "계단으로 뛰다가 마지막엔 직선으로 미끄러져 돌아와요.",
              D, 1, 2, { {0,0,T}, {1,12,T}, {2,0,T}, {3,7,L}, {4,0,X} },
              { {dAmount,100},{dGlide,10} } },
            { "하이퍼팝", "사이렌 스윕", "직선으로 쭉 올라갔다가 곡선으로 부드럽게 내려와요. 빌드업에.",
              D, 2, 0, { {0,-12,L}, {4,12,S}, {8,-12,X} },
              { {dAmount,100},{dGlide,40} } },

            //================================================================ 극적인 효과
            { "극적인 효과", "다운 몬스터", "한 옥타브 내리고 저음을 묵직하게 일그러뜨려 괴물 같은 소리로.",
              R, 2, 0, { {0,1,X}, {8,1,X} },
              { {rAmount,0.6f},{rSpeed,3},{rSmooth,80},{transpose,-12},
                {loVol,120},{loShape,60},{loRamt,30},{loRspd,3},{hiVol,70},{hiShape,40} } },
            { "극적인 효과", "가라앉는 드리프트", "5반음 내린 상태에서 아래쪽으로만 천천히 처져요.",
              R, 2, 0, { {0,0.4f,X}, {6,0.6f,X}, {8,1,X} },
              { {rAmount,2},{rSpeed,1.5f},{rSmooth,100},{transpose,-5},{direction,1},
                {loShape,20},{hiShape,20},{hiVol,80},{dlyWet,30},{dlySpeed,1},{dlyTime,30} } },
            { "극적인 효과", "폭주 다이브", "곡선으로 버티다가 직선으로 2옥타브 아래까지 무너져요.",
              D, 1, 0, { {0,0,S}, {1,-3,S}, {3,-12,L}, {4,-24,X} },
              { {dAmount,100},{dGlide,30},{crush,25},
                {loShape,60},{loRamt,50},{loRspd,6},{hiShape,60},{hiRamt,50},{hiRspd,6} } },
        };
        return presets;
    }
}
