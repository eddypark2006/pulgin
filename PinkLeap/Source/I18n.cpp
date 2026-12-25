#include "I18n.h"
#include <atomic>
#include <map>
#include <string>

namespace PD
{
    static std::atomic<bool> english { false };

    bool isEnglish() noexcept { return english.load(); }
    void setEnglish (bool e) noexcept { english.store (e); }

    juce::String tr (const char* key)
    {
        static const std::map<std::string, std::pair<const char*, const char*>> table {
            { "subtitle",   { "옥타브 점프 · 그릿 · 그레인 피치 이펙트", "Octave jumps · grit · grain pitch effect" } },
            { "init",       { "기본값", "Init" } },
            { "grit",       { "그릿", "Grit" } },
            { "jump",       { "옥타브 점프", "Octave jump" } },
            { "grain",      { "그레인 텍스처", "Grain texture" } },
            { "gchop",      { "그래뉼러 찹", "Granular chop" } },
            { "dchop",      { "드라이 찹", "Dry chop" } },
            { "punch",      { "펀치 드럼", "Punch drums" } },
            { "hyper",      { "하이퍼팝", "Hyperpop" } },
            { "lofi",       { "로파이 & 앰비언트", "Lo-fi & ambient" } },
            { "vocal",      { "보컬 FX", "Vocal FX" } },
            { "glitch",     { "글리치 & 스터터", "Glitch & stutter" } },
            { "safe",       { "키 그대로", "Stays in key" } },
            { "near",       { "키 거의 그대로", "Almost in key" } },
            { "presetPick", { "프리셋 선택", "Choose a preset" } },
            { "initDesc",   { "기본 상태예요. 프리셋을 고르거나 곡선을 직접 그려 보세요.", "Default state. Pick a preset or draw your own curve." } },
            { "masterSub",  { "플러그인 전체 소리 · 프리셋을 바꿔도 유지돼요", "Whole plugin · kept when you change presets" } },
            { "clipWarn",   { "0 dB를 넘어요. Output을 조금 내려 주세요.", "Over 0 dB. Turn Output down a little." } },
            { "gritSub",    { "포화·클립·비트·샘플레이트로 지글지글 거친 질감", "Saturation, clipping, bits, and rate for gritty texture" } },
            { "sat",        { "포화", "Saturation" } },
            { "clipper",    { "클립", "Clipper" } },
            { "tape",       { "테이프", "Tape" } },
            { "tube",       { "튜브", "Tube" } },
            { "fuzz",       { "퍼즈", "Fuzz" } },
            { "soft",       { "소프트", "Soft" } },
            { "hard",       { "하드", "Hard" } },
            { "fold",       { "폴드", "Fold" } },
            { "keyLock",    { "키 고정", "Key Lock" } },
            { "lockOff",    { "끔", "Off" } },
            { "lockOct",    { "옥타브만", "Octaves" } },
            { "lockFifth",  { "5도·4도까지", "5ths, 4ths" } },
            { "lockInfo0",  { "음정을 자유롭게 움직여요. 루프의 키를 벗어날 수 있어요.", "Pitch moves freely and can leave the loop key." } },
            { "lockInfo1",  { "옥타브(±12, ±24)로만 움직여서 메이저·마이너 키를 벗어나지 않아요.", "Moves only by octaves (±12, ±24), so the major or minor key is kept." } },
            { "lockInfo2",  { "옥타브에 5도(+7)·4도(+5)까지 허용해요. 일부 음이 반음 어긋날 수 있어요.", "Allows 5ths (+7) and 4ths (+5) too. A few notes may land a semitone off." } },
            { "dup",        { "2배 복제", "Duplicate x2" } },
            { "shiftL",     { "< 한 칸", "< Shift" } },
            { "shiftR",     { "한 칸 >", "Shift >" } },
            { "big",        { "크게 보기", "Bigger view" } },
            { "small",      { "작게 보기", "Smaller view" } },
            { "bar1",       { "1마디", "1 bar" } },
            { "bar2",       { "2마디", "2 bars" } },
            { "bar4",       { "4마디", "4 bars" } },
            { "bar8",       { "8마디", "8 bars" } },
            { "bar16",      { "16마디", "16 bars" } },
            { "snap16",     { "스냅 1/16", "Snap 1/16" } },
            { "snap8",      { "1/8", "1/8" } },
            { "snap4",      { "1/4", "1/4" } },
            { "snapOff",    { "끔", "Off" } },
            { "shape",      { "구간 모양", "Segment" } },
            { "smooth",     { "부드럽게", "Smooth" } },
            { "linear",     { "직선", "Linear" } },
            { "step",       { "계단", "Step" } },
            { "applyAll",   { "모든 구간에", "Apply to all" } },
            { "deselect",   { "선택 해제", "Deselect" } },
            { "selNone",    { "점을 클릭해서 구간 선택", "Click a point to pick a segment" } },
            { "point",      { "번 점", "" } },
            { "hintDraw",   { "곡선 높이 = 음정 (키 고정 칸에 붙어요) · 빈 곳 클릭: 점 추가 · 점 클릭: 구간 선택 · 드래그: 이동 · 더블클릭/우클릭: 삭제",
                              "Curve height = pitch (snaps to Key Lock steps) · Click empty: add point · Click point: pick segment · Drag: move · Double/right click: delete" } },
            { "hintRandom", { "곡선 높이 = 그 위치에서 흔들리는 세기 · 결과 음정은 키 고정 칸으로 맞춰져요 · 더블클릭/우클릭: 삭제",
                              "Curve height = wobble depth at that spot · Result snaps to Key Lock steps · Double/right click: delete" } },
            { "dupMax",     { "16마디가 최대라 더 늘릴 수 없어요.", "16 bars is the maximum." } },
            { "dupOk",      { "마디로 늘리고 패턴을 이어 붙였어요.", " bars now, pattern repeated." } },
            { "shiftOk",    { "한 칸 이동했어요.", "Shifted one step." } },
            { "wobbleSub",  { "음정이 움직이는 방식", "How the pitch moves" } },
            { "chaos",      { "Chaos (Random)", "Chaos (Random)" } },
            { "pitch",      { "Pitch", "Pitch" } },
            { "pitchSub",   { "음정 전체를 올리거나 내리기", "Shift the whole pitch" } },
            { "dir",        { "흔들림 방향", "Wobble direction" } },
            { "both",       { "위아래", "Both" } },
            { "down",       { "아래로만", "Down" } },
            { "up",         { "위로만", "Up" } },
            { "grainSub",   { "소리를 잘게 쪼개 음정·방향·위치를 바꿔 다시 뿌려요", "Chops the sound and re-scatters the pieces" } },
            { "qFree",      { "자유", "Free" } },
            { "qSemi",      { "반음", "Semi" } },
            { "qOct",       { "옥타브", "Octaves" } },
            { "qFifth",     { "5도+옥타브", "5ths+oct" } },
            { "grainOn",    { "Mix를 올리면 그레인이 켜져요", "Raise Mix to turn grains on" } },
            { "past",       { "과거 <", "past <" } },
            { "now",        { "> 지금", "> now" } },
            { "dlySub",     { "딜레이 시간이 무작위로 흔들려요", "Delay time wobbles randomly" } },
            { "splitSub",   { "저음·고음 각각 따로 일그러뜨리기", "Distort lows and highs separately" } },
            { "bar",        { "마디", "bar" } },
            { "beat",       { "박", "beat" } },
            { "depth",      { "세기", "Depth" } },
            { "scopeIdle",  { "재생하면 거칠어진 파형이 보여요", "Play to see the gritty waveform" } },
        };

        const auto it = table.find (key);
        if (it == table.end()) return juce::String::fromUTF8 (key);
        return juce::String::fromUTF8 (isEnglish() ? it->second.second : it->second.first);
    }
}
