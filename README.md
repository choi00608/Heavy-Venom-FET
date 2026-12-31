# Heavy Venom FET

**한국어** · [English](README.en.md) · WhiteSnake Studios

**1.0.0 · macOS 12 이상 · Apple Silicon / Intel Universal · AU / VST3 / Standalone**

Heavy Venom FET은 1176 계열의 피드백 동작에서 출발한 모노·스테레오 컴프레서입니다. Input으로 소리를 밀어 넣고 Attack과 Release로 첫 타격과 여운을 조절합니다. Ratio 버튼을 하나씩 누르거나 여러 개를 드래그해 압축과 배음의 변화를 함께 들어 보세요.

[설치 안내](docs/installation.md) · [사용 설명서](docs/user-guide.md) · [조작과 자동화](docs/controls.md) · [측정 결과](docs/validation.md) · [변경 이력](CHANGELOG.md)

[![Heavy Venom FET 1.0.0의 기본 화면. 4:1, Attack 4, Release 5, GR 미터](docs/images/overview.png)](docs/images/retina.png)

## 설치

이 저장소의 [**Releases · v1.0.0**](https://github.com/choi00608/Heavy-Venom-FET/releases/tag/v1.0.0)에서 [`HeavyVenomFET-1.0.0-macOS-Universal.pkg`](https://github.com/choi00608/Heavy-Venom-FET/releases/download/v1.0.0/HeavyVenomFET-1.0.0-macOS-Universal.pkg)를 선택하면 AU, VST3, 독립 실행 앱을 함께 설치할 수 있습니다. 원하는 형식만 사용자 계정에 설치하려면 같은 버전의 [`.tar.gz`](https://github.com/choi00608/Heavy-Venom-FET/releases/download/v1.0.0/HeavyVenomFET-1.0.0-macOS-Universal.tar.gz)를 사용하세요. GitHub의 **Source code** 항목은 개발용 소스입니다.

번들은 로컬 임시 서명이며 설치 패키지에는 Developer ID 서명과 Apple 공증이 없습니다. [설치 위치와 확인 절차](docs/installation.md)를 먼저 읽어 주세요.

[SHA-256 체크섬 파일](https://github.com/choi00608/Heavy-Venom-FET/releases/download/v1.0.0/SHA256SUMS.txt)

## 첫 소리 만들기

1. Logic Pro에서 오디오 트랙의 **Audio FX → Audio Units → WhiteSnake Studios → Heavy Venom FET**을 엽니다.
2. **4:1 · Attack 4 · Release 5 · SC INT**로 시작합니다. 가장 큰 음에서 GR 바늘이 3~6 dB 움직일 때까지 Input을 올립니다.
3. Output으로 원음과 음량을 맞춘 뒤 BYPASS로 비교합니다. 첫 타격을 더 남기려면 Attack을 낮추고, 다음 음까지 눌리면 Release를 높여 보세요.

| 원하는 변화 | 시도해 볼 설정 |
|---|---|
| 보컬의 큰 음만 살짝 누르기 | 2:1에서 시작해 Input으로 압축량을 정합니다. |
| 드럼의 첫 타격과 여운 강조 | 4:1에서 20:1까지 드래그해 All Buttons를 켭니다. |
| 킥 때문에 믹스 전체가 눌리는 현상 완화 | SC HPF를 60, 90, 150 Hz 순으로 올려 봅니다. |
| 킥이 칠 때 베이스에 공간 만들기 | 베이스에 플러그인을 열고 킥 트랙이나 버스를 연결한 뒤 SC를 EXT로 바꿉니다. |

[![네 개의 Ratio 버튼을 함께 선택한 All Buttons 모드](docs/images/all.png)](docs/user-guide.md#ratio-복수-선택)

## 주요 기능

- 단일 Ratio 5개, 인접 버튼 조합 5개, All Buttons까지 총 11개 모드
- 입력단·감쇠단·출력단의 새츄레이션, 4배 오버샘플링, 48샘플 고정 지연
- AU·VST3에서 모노·스테레오 외부 키 지원. Standalone에서는 내부 검출과 SC HPF 사용
- GR, +8, +4, +2, OFF 미터와 노브 값 직접 입력
- 세 형식에서 공유하는 사용자 프리셋과 DAW 자동화

1.0.0은 0.1.11의 사운드와 기존 세션 설정을 유지합니다. [Logic Pro에서 검증한 라우팅과 바운스](docs/validation.md)를 확인하세요.

## 개발과 라이선스

[빌드와 테스트](docs/development.md) · [버전과 배포](docs/releases.md) · [기여 안내](CONTRIBUTING.md) · [문서 목록](docs/README.md)

자체 코드와 문서에는 [MIT 라이선스](LICENSE)가 적용됩니다. JUCE 및 외부 구성 요소의 조건은 [외부 소프트웨어 고지](THIRD_PARTY_NOTICES.md)를 참고하세요. Heavy Venom FET은 WhiteSnake Studios의 독립적인 구현입니다.
