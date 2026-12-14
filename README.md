# WaveScope: Logic Pro용 실시간 파형(오실로스코프) 플러그인

트랙에 Audio FX로 걸면 들어오는 오디오의 파형을 실시간으로 보여줍니다. 소리는 바꾸지 않고 그대로 통과시킵니다.

## 기능
- 60fps 실시간 파형 표시 (스테레오는 L+R 모노 합산)
- **Time**: 화면 가로 폭 1–200 ms
- **Zoom**: 세로 확대 0.25–16배
- **Trigger**: 상승 제로크로싱에 맞춰 주기 신호를 화면에 고정
- **Freeze**: 현재 화면 멈춤
- 창 크기 조절 가능 (오른쪽 아래 모서리)

## 준비물 (Mac)
1. Xcode (App Store) 설치 후 한 번 실행해서 추가 구성요소 설치
2. CMake: `brew install cmake` (Homebrew 필요)

## 빌드
```bash
cd WaveScope
cmake -B build -G Xcode
cmake --build build --config Release
```
처음 빌드할 때 JUCE를 자동으로 내려받으므로 몇 분 걸립니다.
빌드가 끝나면 플러그인이 자동으로 복사됩니다:
- AU: `~/Library/Audio/Plug-Ins/Components/WaveScope.component`
- VST3: `~/Library/Audio/Plug-Ins/VST3/WaveScope.vst3`

## Logic Pro에서 쓰기
1. 검증 테스트(선택): `auval -v aufx Wvsc Mstd` → 마지막에 `AU VALIDATION SUCCEEDED`
2. Logic Pro 실행 → **Logic Pro > 설정 > Plug-in Manager**에서 WaveScope가 보이지 않거나 실패로 표시되면 선택 후 **Reset & Rescan Selection**
3. 오디오 트랙 Audio FX 슬롯 → **Audio Units > MyStudio > WaveScope**

## 바꿔 볼 만한 곳
- 이름/제조사: `CMakeLists.txt`의 `COMPANY_NAME`, `PRODUCT_NAME`, `PLUGIN_MANUFACTURER_CODE`, `PLUGIN_CODE`
  (코드를 바꾸면 auval 명령의 코드도 같이 바꾸세요)
- 색상: `Source/PluginEditor.cpp` 맨 위 `waveColour` 등
- 그리기 로직: `WaveScopeEditor::paint()`

## 구조
- `PluginProcessor` — 오디오 스레드. 샘플을 락프리 FIFO(`ScopeFifo`)에 넣기만 함 (할당/락 없음)
- `PluginEditor` — UI 스레드. 60Hz 타이머로 FIFO를 읽어 링 버퍼에 쌓고, 트리거 위치를 찾아 그림.
  샘플이 픽셀보다 많으면 픽셀 열마다 최소/최대값을 그려서 고주파도 깨지지 않게 표시
