# Contour EQ

`Parametric_EQ_VST_UI.html` 디자인을 그대로 옮긴 JUCE 8 기반 파라메트릭 EQ 플러그인입니다 (VST3 / AU / Standalone).
ZLEqualizer의 구조(아날로그 매칭 필터 설계, 컷 필터 캐스케이드, M/S 처리, 밴드 솔로, FFT 분석기)를 참고했고,
DSP 코드는 처음부터 새로 작성했습니다.

![screenshot](docs/screenshot.png)

## 기능

| 영역 | 내용 |
|---|---|
| 밴드 | 최대 10개 · Low cut / Low shelf / Bell / High shelf / High cut |
| 컷 슬로프 | 12 / 24 / 36 / 48 dB/oct (Butterworth 캐스케이드, Q로 공진 조절) |
| 필터 설계 | Matched-Z(아날로그 매칭) 바이쿼드 → 고역에서도 커브가 찌그러지지 않음. 48 kHz 기준 5 kHz 이하 오차 < 0.4 dB |
| 채널 | Stereo / Mid / Side |
| 분석기 | Pre / Post / Off (4096 FFT, 4.5 dB/oct 틸트) |
| 출력 | 출력 게인 ±12 dB, 위상 반전, 바이패스(클릭 없는 크로스페이드), L/R 피크 미터 + 피크 홀드 |
| 편집 | Undo / Redo, A/B 비교 + 복사, 밴드 솔로(오디션) |
| 프리셋 | 팩토리 프리셋 7개 폴더 / 15개, 사용자 프리셋 저장 · 폴더 생성 |
| 창 | 비율 고정 리사이즈(60–200%), 우측 상단 버튼으로 140% 전환 |

모든 파라미터는 DAW에서 자동화할 수 있고(밴드당 active/on/type/freq/gain/q/slope + output/bypass/channel/phase),
파라미터 변경은 내부적으로 스무딩됩니다.

## 조작법

- **빈 곳 더블클릭**: 밴드 추가 (Bell)
- **노드 드래그**: 주파수 + 게인 (Shift = 미세 조정, Ctrl/Cmd = 주파수만)
- **노드 휠**: Q 조절 (밴드가 선택된 상태면 그래프 아무 곳에서나)
- **노드 더블클릭**: 게인 0 dB로 리셋
- **노드 우클릭**: 밴드 on/off
- **Delete / Backspace**: 선택한 밴드 삭제 · **Esc**: 선택 해제
- 밴드 팝업의 값(FREQ/GAIN/Q)을 **더블클릭**하면 직접 입력 (`1.2k`, `-3`, `0.7` 등)
- 출력 노브: 세로 드래그 / 휠 / 더블클릭 = 0 dB · 미터 위 숫자 클릭 = 피크 홀드 리셋

사용자 프리셋 저장 위치:
- Windows `%APPDATA%\Contour Audio\Contour EQ\Presets`
- macOS `~/Library/Contour Audio/Contour EQ/Presets`
- Linux `~/.config/Contour Audio/Contour EQ/Presets`

## GitHub 자동 빌드 (직접 컴파일하지 않아도 됨)

이 저장소를 GitHub에 올리면 `.github/workflows/build.yml`이 push마다 Windows / macOS / Linux 빌드를 자동으로 돌립니다.

1. 저장소의 **Actions** 탭 → 가장 최근 "Build" 실행 클릭 (10–20분 소요)
2. 완료 후 아래 **Artifacts**에서 `ContourEQ-Windows` / `ContourEQ-macOS` 다운로드
3. 압축을 풀고 설치
   - Windows: `Contour EQ.vst3` → `C:\Program Files\Common Files\VST3\`
   - macOS: `Contour EQ.vst3` → `~/Library/Audio/Plug-Ins/VST3/`, `Contour EQ.component` → `~/Library/Audio/Plug-Ins/Components/`
     서명되지 않은 빌드라서 처음 한 번은 터미널에서 실행:
     `xattr -cr ~/Library/Audio/Plug-Ins/VST3/"Contour EQ.vst3" ~/Library/Audio/Plug-Ins/Components/"Contour EQ.component"`
4. DAW에서 플러그인 재스캔

## 직접 빌드

필요: CMake 3.22+, C++20 컴파일러 (VS 2022 / Xcode 15 / GCC 11+ / Clang 14+).
JUCE는 `./JUCE` 폴더에 없으면 CMake가 GitHub에서 8.0.9를 자동으로 받아옵니다.

```bash
# (선택) JUCE를 직접 받아두기
git clone --depth 1 --branch 8.0.9 https://github.com/juce-framework/JUCE.git

cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

- Windows (VS 2022): `cmake -B build -G "Visual Studio 17 2022"` 후 `cmake --build build --config Release`
- macOS: `cmake -B build -G Xcode` (VST3 + AU + Standalone)
- Linux: `sudo apt install libasound2-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxcomposite-dev libfreetype-dev libfontconfig1-dev`

결과물: `build/ContourEQ_artefacts/Release/VST3/Contour EQ.vst3`
빌드 후 플러그인 폴더에 자동 복사하려면 `-DCONTOUR_COPY_PLUGIN=ON`.

### 테스트

```bash
cmake -B build-test -DCONTOUR_BUILD_TESTS=ON -DCONTOUR_FORMATS=Standalone
cmake --build build-test --target ContourDspTest ContourSnapshot
./build-test/ContourDspTest              # 필터 설계 vs 아날로그 원형 오차 + 안정성 검사
./build-test/ContourSnapshot measure     # 실제 processBlock 출력 = 화면 커브인지 사인파로 측정
./build-test/ContourSnapshot shot.png "Vocal polish" 2   # 에디터를 PNG로 렌더링
```

## 소스 구성

```
source/
  dsp/FilterDesign.h     필터 계수 설계 (JUCE 비의존, 헤더 온리)
  Params.*               파라미터 레이아웃 / 포맷터
  Presets.*              팩토리 프리셋
  PresetManager.*        팩토리 + 사용자 프리셋 로드/저장
  PluginProcessor.*      오디오 처리 (32샘플 청크, 스무딩, M/S, 솔로, 바이패스, 분석기 FIFO, 미터, A/B)
  PluginEditor.*         1120×680 디자인 좌표계 + 스케일
  gui/CurveView.*        응답 그래프, 노드, 분석기
  gui/BandPopup.*        밴드 편집 카드
  gui/Panels.*           상단바, 프리셋 브라우저, 미터/출력, 하단바, 이름 입력창
  gui/Theme.*            색상, 폰트(Inter, JetBrains Mono), 아이콘
```

## 라이선스

Contour EQ는 **GNU AGPL-3.0** (`LICENSE.md`)으로 배포됩니다.

- ZLEqualizer는 **AGPL-3.0**입니다. 이 프로젝트는 구조와 아이디어만 참고했고 ZLEqualizer 코드를 복사하지 않았습니다.
- JUCE 8은 AGPL-3.0 또는 상용 라이선스입니다. 플러그인을 비공개로 배포하거나 판매하려면 JUCE 상용 라이선스가 필요합니다.
- Inter, JetBrains Mono 폰트는 SIL OFL 1.1 (`assets/fonts/*-OFL.txt`).
- VST는 Steinberg Media Technologies GmbH의 상표입니다.
