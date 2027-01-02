# 버전과 배포

[빌드와 테스트](development.md) · [검증 결과](validation.md) · [변경 이력](../CHANGELOG.md)

## 버전 관리

[version.json](../version.json)의 버전, UTC 예약 시각, 소스 지문을 AU·VST3·Standalone이 공유합니다. [버전 스크립트](../scripts/versioning.py)는 CMake 구성 시 입력 파일의 내용을 확인해 변경이 있으면 패치 번호를 한 번 올립니다. 설치 재시도, 같은 빌드 반복, 문서·테스트만 바뀐 경우에는 기존 번호를 유지합니다.

릴리스 태그는 버전 앞에 v를 붙입니다. 1.0.3의 태그는 `v1.0.3`입니다. Git 태그를 만들기 전에 버전 파일과 빌드 결과가 일치하는지 확인합니다.

## 파일 생성

[빌드와 테스트](development.md)를 마친 뒤 프로젝트 루트에서 실행합니다. 첫 명령은 번들을 검증하고 PKG를 생성합니다. 이어서 사용자 설치용 압축 파일과 두 파일의 체크섬 목록을 만듭니다.

```sh
set -e
python3 scripts/package.py
version=$(python3 -c 'import json; print(json.load(open("version.json"))["version"])')
name="HeavyVenomFET-${version}-macOS-Universal"
COPYFILE_DISABLE=1 tar -czf "dist/$name.tar.gz" LICENSE THIRD_PARTY_NOTICES.md \
  packaging/resources/THIRD-PARTY-LICENSES.txt packaging/resources/AGPL-3.0.txt \
  -C build.noindex/FET1176_artefacts/Release \
  "AU/Heavy Venom FET.component" "VST3/Heavy Venom FET.vst3" "Standalone/Heavy Venom FET.app"
(cd dist && shasum -a 256 "$name.pkg" "$name.tar.gz" > SHA256SUMS.txt && shasum -a 256 -c SHA256SUMS.txt)
```

`dist/`의 해당 버전 PKG, tar.gz와 SHA256SUMS.txt가 릴리스 첨부 대상입니다. 이전 버전의 파일이나 로컬 테스트 세션은 제외합니다. PKG를 다시 생성하면 해시가 달라질 수 있으므로 최종 산출물에서 목록을 다시 만듭니다.

## 라이선스 점검

1. JUCE 버전, 형식 또는 컴파일 옵션이 바뀌면 공통 코드와 각 형식의 컴파일 의존성 목록을 JUCE의 `JUCE.spdx.json`과 대조합니다. macOS Makefiles 빌드에서는 `CMakeFiles/FET1176{,_AU,_VST3,_Standalone}.dir` 아래의 `.d` 파일을 사용합니다.
2. 새 구성 요소와 하위 소스의 개별 고지, 실제 링크 대상을 확인한 뒤 [고지 목록](../THIRD_PARTY_NOTICES.md), [고지 본문](../packaging/resources/THIRD-PARTY-LICENSES.txt), [검사 항목](../tests/test_notices.py)을 함께 갱신합니다. 자동 검사는 현재 목록을 기준으로 합니다.
3. 각 번들의 `Contents/Resources/`에서 LICENSE, JUCE-LICENSE.md, AGPL-3.0.txt, THIRD-PARTY-LICENSES.txt를 확인합니다. 배포 주체가 선택한 JUCE 라이선스의 자격 및 배포 조건도 확인합니다.

## 공개 전 확인

1. 새 소스 사본에서 JUCE를 준비해 빌드하고 CTest, 에디터와 두 호스트 검사를 실행합니다.
2. 공통 버전, 패널 표시와 설치 파일 이름을 대조합니다. 기존 프리셋과 DAW 세션 복원을 확인합니다.
3. PKG와 tar.gz를 별도 폴더에 풀어 세 번들의 아키텍처·코드 서명·파일 내용을 빌드 결과와 비교합니다.
4. [외부 소프트웨어 고지](../THIRD_PARTY_NOTICES.md), 배포 조건, 서명과 공증 상태를 확인합니다. 릴리스 본문에는 지원 환경과 설치 방식, 확인된 제한을 함께 적습니다.
