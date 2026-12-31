# Heavy Venom FET

**한국어** · [English](README.en.md) · WhiteSnake Studios

1176 스타일의 모노·스테레오 FET 컴프레서입니다.

**v1.0.2 · macOS 12 이상 · Apple Silicon / Intel · AU / VST3 / Standalone**

[전체 설치용 PKG](https://github.com/choi00608/Heavy-Venom-FET/releases/download/v1.0.2/HeavyVenomFET-1.0.2-macOS-Universal.pkg) · [개별 설치용 tar.gz](https://github.com/choi00608/Heavy-Venom-FET/releases/download/v1.0.2/HeavyVenomFET-1.0.2-macOS-Universal.tar.gz) · [SHA-256](https://github.com/choi00608/Heavy-Venom-FET/releases/download/v1.0.2/SHA256SUMS.txt) · [설치 안내](docs/installation.md)

[![Heavy Venom FET 1.0.2 기본 화면](docs/images/overview.png)](docs/images/retina.png)

## 기능

| 항목 | 지원 내용 |
|---|---|
| 조절 | Input, Output, Attack, Release 및 숫자 직접 입력 |
| Ratio | 2:1, 4:1, 8:1, 12:1, 20:1, [복수 버튼 조합 5개와 All Buttons](docs/user-guide.md#ratio-복수-선택) |
| 사이드체인 | 내부 검출, AU·VST3의 외부 모노·스테레오 트랙 및 버스 입력 |
| 검출용 하이패스 필터 | OFF, 60 Hz, 90 Hz, 150 Hz |
| VU 미터 | GR, +8, +4, +2, OFF |
| 신호 처리 | 입력·감쇠·출력 3단 새츄레이션, 4배 오버샘플링, 48샘플 고정 지연 |
| 설정 관리 | 세 형식에서 공유하는 사용자 프리셋, AU·VST3 파라미터 자동화 |

## 문서

[사용 설명서](docs/user-guide.md) · [파라미터](docs/controls.md) · [측정 결과](docs/validation.md) · [변경 이력](CHANGELOG.md) · [빌드와 테스트](docs/development.md) · [배포](docs/releases.md) · [기여 안내](CONTRIBUTING.md)

## 서명과 라이선스

번들은 ad-hoc 서명입니다. 설치 패키지에는 Developer ID 서명과 Apple 공증이 없습니다.

- 자체 코드와 문서 — [MIT 라이선스](LICENSE)
- JUCE 9.0.5 — AGPLv3 또는 JUCE 상용 라이선스. [JUCE 및 외부 구성 요소 고지](THIRD_PARTY_NOTICES.md)

1.0.2 빌드부터 세 형식의 고지 파일은 각 번들의 `Contents/Resources/`에 있습니다. [외부 라이브러리 라이선스 전문](packaging/resources/THIRD-PARTY-LICENSES.txt)
