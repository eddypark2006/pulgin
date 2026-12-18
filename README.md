# MyStudio 플러그인 (Logic Pro용 AU / VST3)

| 플러그인 | 설명 |
|---|---|
| **PitchDrift** | 루프의 음정을 무작위로 흔들거나, 그린 곡선대로 움직이는 핑크 이펙트. RANDOMSYNTH 스타일 셰이퍼·랜덤 딜레이·22개 프리셋 포함 |
| **WaveScope** | 실시간 파형(오실로스코프) 표시 |

## 다운로드
GitHub의 **Actions** 탭 → 최신 성공 빌드 → 아래 **Artifacts**의 `Plugins-mac`.

## 설치 (Mac)
1. 받은 zip을 풀고, 안의 `Plugins-mac.zip`도 풀어요.
2. `.component` 파일들을 `~/Library/Audio/Plug-Ins/Components` 에 넣어요.
3. 터미널에서 차단 해제:
   ```
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/PitchDrift.component ~/Library/Audio/Plug-Ins/Components/WaveScope.component
   ```
4. Logic Pro → 오디오 트랙 Audio FX → Audio Units → MyStudio.

## PitchDrift 사용법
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
