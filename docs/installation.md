# 설치와 업데이트

[Heavy Venom FET](../README.md) · [사용 설명서](user-guide.md) · [English](#installation-in-english)

macOS 12 이상에서 Apple Silicon과 Intel을 지원합니다. DAW에는 AU 또는 VST3를 추가하고, DAW 없이 사용하려면 독립 실행 앱을 여세요.

## 설치 파일 선택

GitHub의 [**Releases → v1.0.2 → Assets**](https://github.com/choi00608/Heavy-Venom-FET/releases/tag/v1.0.2)에서 아래 파일 중 하나를 선택합니다. 한 Mac에서는 같은 형식을 한 위치에만 두는 것이 좋습니다. 설치 전에는 열려 있는 프로젝트를 저장하고 DAW와 Heavy Venom FET 앱을 종료합니다.

| 파일 | 용도 |
|---|---|
| [`HeavyVenomFET-1.0.2-macOS-Universal.pkg`](https://github.com/choi00608/Heavy-Venom-FET/releases/download/v1.0.2/HeavyVenomFET-1.0.2-macOS-Universal.pkg) | 관리자 인증 후 모든 사용자에게 세 형식을 함께 설치 |
| [`HeavyVenomFET-1.0.2-macOS-Universal.tar.gz`](https://github.com/choi00608/Heavy-Venom-FET/releases/download/v1.0.2/HeavyVenomFET-1.0.2-macOS-Universal.tar.gz) | 원하는 형식만 현재 계정에 수동 설치 |
| [`SHA256SUMS.txt`](https://github.com/choi00608/Heavy-Venom-FET/releases/download/v1.0.2/SHA256SUMS.txt) | 위 두 파일의 SHA-256 확인용 목록 |

`.pkg`는 설치 프로그램을 열어 안내를 따르세요. `.tar.gz`는 Finder에서 압축을 풀고 AU, VST3, Standalone 폴더 안의 번들을 아래 위치로 복사합니다. Finder에서 **이동 → 폴더로 이동**을 열면 경로를 직접 입력할 수 있습니다. 해당 폴더가 없으면 먼저 만드세요.

| 번들 | 현재 계정 | 모든 사용자 |
|---|---|---|
| Heavy Venom FET.component | `~/Library/Audio/Plug-Ins/Components/` | `/Library/Audio/Plug-Ins/Components/` |
| Heavy Venom FET.vst3 | `~/Library/Audio/Plug-Ins/VST3/` | `/Library/Audio/Plug-Ins/VST3/` |
| Heavy Venom FET.app | `~/Applications/` | `/Applications/` |

## 파일 확인과 첫 실행

번들은 ad-hoc 서명이며 설치 패키지는 Developer ID 서명과 Apple 공증을 거치지 않았습니다. macOS에서 실행을 차단할 수 있습니다. 예상한 배포처에서 받았는지 확인하고, 다운로드한 폴더에서 해당 파일의 SHA-256을 같은 릴리스의 목록과 대조하세요. 값이 다르면 설치를 중단하세요.

```sh
shasum -a 256 HeavyVenomFET-1.0.2-macOS-Universal.pkg
```

- **Logic Pro**를 다시 열고 오디오 트랙의 Audio FX에서 Audio Units → WhiteSnake Studios → Heavy Venom FET을 고릅니다. 목록에 없다면 플러그인 관리자에서 해당 AU를 선택하고 다시 스캔합니다.
- **VST3**를 지원하는 DAW에서 플러그인을 다시 검색하고 오디오 효과 목록에서 Heavy Venom FET을 찾습니다.
- **Standalone**은 처음에 입력이 음소거됩니다. 헤드폰이나 오디오 인터페이스에서 낮은 출력 레벨로 시작하고 Settings에서 입출력을 확인한 뒤 모니터링합니다. 외부 키는 AU·VST3에서 사용하세요.

## 업데이트와 제거

설치 위치를 바꾸려면 기존 번들을 플러그인 검색 경로 밖에 백업한 뒤 새 버전을 설치하세요. 초기 이름인 FET 1176과 Heavy Venom FET은 같은 식별자를 사용합니다. DAW 재시작 후 패널 오른쪽 아래에서 **v1.0.2**를 확인합니다.

제거하려면 위 표에서 직접 설치한 번들만 다른 곳으로 옮깁니다. 사용자 프리셋은 `~/Library/Audio/Presets/WhiteSnake Studios/Heavy Venom FET/`에 별도로 보관됩니다. 이 폴더를 유지하면 다시 설치해도 프리셋을 사용할 수 있습니다.

## Installation in English

On macOS 12 or later, save your projects and close your DAW and the standalone app. Choose one installation method per format.

- **All users** — Open the Universal `.pkg` from the release and follow the installer. Administrator authentication is required.
- **Your account** — Extract the Universal `.tar.gz`. Copy the component to `~/Library/Audio/Plug-Ins/Components/`, the VST3 bundle to `~/Library/Audio/Plug-Ins/VST3/`, and the application to `~/Applications/`. Create missing folders first.
- **Verification** — Run `shasum -a 256` on your download and compare its hash with the release's `SHA256SUMS.txt`. The bundles use ad-hoc signatures. The installer lacks Developer ID signing and notarization, so macOS may block it.
- **Updates** — Avoid duplicate installations across user and system folders. Restart the host and rescan plug-ins if needed. Check the version in the bottom right corner. Presets are stored separately under `~/Library/Audio/Presets/WhiteSnake Studios/Heavy Venom FET/`.
