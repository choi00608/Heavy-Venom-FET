# 빌드와 테스트

[문서 목록](README.md) · [기여 안내](../CONTRIBUTING.md) · [측정 결과](validation.md) · [배포 절차](releases.md)

## 개발 환경

macOS에서 macOS SDK를 포함한 Xcode 개발 도구, C++17을 지원하는 Apple Clang, CMake 3.22 이상, Python 3.9 이상을 사용합니다. 기본 빌드 대상은 macOS 12.0 이상, arm64와 x86_64입니다. 아래 명령은 저장소 루트에서 실행합니다.

## 처음 빌드하기

```sh
sh scripts/setup_juce.sh
cmake -S . -B build.noindex -DCMAKE_BUILD_TYPE=Release
cmake --build build.noindex --config Release -j 6
ctest --test-dir build.noindex --output-on-failure
```

CMake 구성 전에 [준비 스크립트](../scripts/setup_juce.sh)를 실행하세요. JUCE 9.0.5를 공식 태그에서 내려받아 SHA-256을 대조하고 `vendor/JUCE-9.0.5`에 풉니다. 기존 폴더가 있으면 필수 경로만 확인하고 재사용합니다. 오프라인에서는 같은 아카이브의 경로를 인수로 지정합니다.

```sh
sh scripts/setup_juce.sh /path/to/JUCE-9.0.5.tar.gz
```

[공통 버전](../version.json)은 제품 소스, JUCE 빌드 입력, 리소스와 패키지 정의의 내용에 따라 예약됩니다. SDK가 없는 상태로 CMake부터 실행하면 소스 지문이 달라질 수 있습니다. 같은 입력의 재빌드와 문서·테스트 수정은 번호를 유지합니다.

## 산출물과 점검

`build.noindex/FET1176_artefacts/Release/` 아래 AU, VST3, Standalone 폴더에 각 번들이 생성됩니다. 빌드는 설치된 번들을 교체하지 않습니다. CTest의 dynamics, sidechain, presets, external, versioning은 DSP, 검출 필터, 상태 복원, 외부 입력, 버전 예약을 검사합니다. notices는 [외부 구성 요소](../THIRD_PARTY_NOTICES.md) 17개의 이름과 버전, SDK의 라이선스 원문과 세 번들의 고지 파일을 대조합니다.

Standalone 빌드는 [앱 아이콘 원본](../assets/HeavyVenomFETIcon.png)을 `sips`와 `iconutil`로 변환합니다. [아이콘 빌드 설정](../cmake/StandaloneIcon.cmake)은 16, 32, 128, 256, 512포인트의 일반 및 Retina 이미지를 `AppIcon.icns`에 묶어 앱 서명 전에 포함합니다. AU와 VST3에는 이 리소스를 추가하지 않습니다.

로그인한 macOS GUI 세션에서 에디터와 VST3를 추가로 검사합니다.

```sh
build.noindex/Preview build.noindex/preview.png
build.noindex/Preview build.noindex/click.png click
build.noindex/HostCheck_artefacts/Release/HostCheck 'build.noindex/FET1176_artefacts/Release/VST3/Heavy Venom FET.vst3'
```

[설치 안내](installation.md)에 따라 테스트하려는 AU를 등록한 뒤 아래 명령을 실행합니다. auval의 Component Version이 대상 버전인지 확인하세요. 이 두 명령은 macOS가 등록한 AU를 엽니다.

```sh
auval -v aufx Fet7 Wsst
build.noindex/HostCheck_artefacts/Release/HostCheck au
```

## 측정 자료 다시 만들기

```sh
version=$(python3 -c 'import json; print(json.load(open("version.json"))["version"])')
build.noindex/DspCheck > "docs/DSP_${version}.csv"
build.noindex/SidechainCheck > "docs/SC_HPF_${version}.csv"
python3 scripts/plot.py
```

## 코드 찾기

| 위치 | 역할 |
|---|---|
| [Fet.h](../Source/Fet.h) | 포화, 피드백 검출, 어택·릴리스, 4배 오버샘플링 |
| [Processor.cpp](../Source/Processor.cpp) | 버스와 실시간 처리, 자동화 및 DAW 상태 |
| [Editor.cpp](../Source/Editor.cpp) | 랙 패널, 노브, Ratio, VU 미터 |
| [Presets.h](../Source/Presets.h) · [PresetControls.h](../Source/PresetControls.h) | 파일 저장과 호환 처리, 프리셋 및 SC 메뉴 |
| [Routing.h](../tests/Routing.h) | 프로세서와 호스트에서 공유하는 외부 입력 검사 |
