# MyStudio 플러그인 (Logic Pro용 AU / VST3)

| 플러그인 | 설명 |
|---|---|
| **Pink Leap** v2.1 (구 PitchDrift) | 옥타브 점프 중심 피치 이펙트. 키 고정, 그릿(거친 질감), 그레인, 마스터 Mix/Output, 한/영 전환, 프리셋 47개 |
| **Lanegraph** (구 WaveScope) | v3.0: Lanegraph 화면 추가 — 벡터 · 산맥 스펙트럼 · 피아노롤 · 파형/대역 줄 · 3D 레인 · 건반, MIDI 입력(MIDI 제어 이펙트) 또는 소리 분석, 루프 때 앞으로 올 음 미리 보기, 색 조합 11종. 기존 스코프 화면 (v2.1: 컬러 12종 + 레트로 스킨 6종, 스타일 9종 — Line·Glow·Filled·Mirror·Bars·Dots·Stereo·Vectorscope·Spectrum, BPM 동기화(1/16~4마디), 재생 시간·마디·BPM 표시, 크기 S/M/L/XL) |

## 다운로드
GitHub의 **Actions** 탭 → 최신 성공 빌드 → 아래 **Artifacts**의 `Plugins-mac`.

## 설치 (Mac)
1. 받은 zip을 풀고, 안의 `Plugins-mac.zip`도 풀어요.
2. `.component` 파일들을 `~/Library/Audio/Plug-Ins/Components` 에 넣어요.
3. 터미널에서 차단 해제:
   ```
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"Pink Leap.component" ~/Library/Audio/Plug-Ins/Components/Lanegraph.component
   ```
4. Logic Pro → 오디오 트랙 Audio FX → Audio Units → MyStudio.

## Pink Leap 사용법
- **Random 모드**: 곡선 높이 = 그 위치에서 음정이 흔들리는 세기. Amount / Speed / Smooth로 흔들림 성격을 정해요.
- **Draw 모드**: 곡선 높이 = 음정(반음). 점을 찍고 구간마다 부드럽게 / 직선 / 계단을 고를 수 있어요.
- 곡선은 Logic 재생 위치(마디)에 맞춰 움직여요.
- 빈 곳 클릭 = 점 추가, 점 클릭 = 구간 선택, 드래그 = 이동, 더블클릭/우클릭 = 삭제, 노브 더블클릭 = 기본값.
- **Chaos / Spike**: 랜덤 변화의 간격을 불규칙하게, 가끔 크게 튀게.
- **Pitch**: Transpose로 음정 전체를 최대 2옥타브 내리기.
- **Random Delay / Split Shaper**: RANDOMSYNTH의 delay random time wet, randomize delay speed, synth 1(high)/synth 2(bass) volume, waveshape, random waveshape amount/speed.
- 프리셋은 플러그인 위쪽 메뉴와 Logic의 프리셋 메뉴 둘 다에서 고를 수 있어요.
- 피치 시프트 처리 때문에 80ms 지연이 생기지만 Logic이 자동으로 보정해요.

## 직접 빌드
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```
피치 시프트 엔진: [Signalsmith Stretch](https://github.com/Signalsmith-Audio/signalsmith-stretch) (MIT).
