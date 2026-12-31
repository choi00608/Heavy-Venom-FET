# 조작과 자동화

[사용 설명서](user-guide.md) · [프로세서의 파라미터 정의](../Source/Processor.cpp) · [신호 처리](../Source/Fet.h)

## 파라미터

| DAW 이름 | ID | 범위 또는 선택지 | 기본값 |
|---|---|---|---|
| Input (dB) | `input` | −24~+30 dB | 0 dB |
| Output (dB) | `output` | −36~+18 dB | 0 dB |
| Attack | `attack` | 1~7 | 4 |
| Release | `release` | 1~7 | 5 |
| Ratio | `ratioMode` | 아래 11개 모드 | 4:1 |
| GR Off | `grOff` | Off / On | Off |
| Bypass | `bypass` | Off / On | Off |
| Meter | `meter` | GR / +4 / +8 | GR |
| Meter Off | `meterOff` | Off / On | Off |
| SC HPF | `scHpf` | OFF / 60 / 90 / 150 Hz | OFF |
| Meter +2 | `meterPlus2` | Off / On | Off |
| SC Source | `scSource` | INT / EXT | INT |

입력, 출력, 어택, 릴리스의 표시 단위는 0.01입니다. Attack과 Release는 숫자가 클수록 빠릅니다. 시간은 Ratio 조합과 압축 이력에 따라 달라집니다.

Ratio 자동화의 인덱스 0~10은 다음 순서를 따릅니다.

```text
2:1  4:1  8:1  12:1  20:1  4+8  8+12  12+20  4+8+12  8+12+20  All
```

All은 4, 8, 12, 20 버튼을 함께 누른 상태입니다. 복수 모드는 각각 하나의 Ratio 값으로 저장됩니다. 개별 버튼을 별도 트랙으로 자동화하지 않아도 됩니다.

## 미터와 우선순위

| 패널 버튼 | 표시 |
|---|---|
| GR | 게인 감소량 |
| +8 | 0 VU = −14 dBFS RMS |
| +4 | 0 VU = −18 dBFS RMS |
| +2 | 0 VU = −20 dBFS RMS |
| OFF | 미터 표시 끔 |

Meter Off가 켜져 있으면 표시가 꺼집니다. 다시 켜면 Meter +2가 우선하고, +2를 해제하면 Meter에 저장된 값이 나타납니다. 패널에서 GR, +8, +4 중 하나를 누르면 +2가 해제됩니다. 이 구성은 기존 세션의 Meter 자동화 값을 보존합니다.

## 신호 경로와 저장 상태

- **INT**에서는 입력과 감쇠단을 지난 신호를 Output 앞에서 검출합니다. **EXT**에서는 외부 키에 같은 Input과 피드백 감쇠를 적용해 검출합니다. 스테레오는 좌우 검출 신호 절댓값 중 큰 값으로 양쪽 감쇠량을 정합니다.
- SC HPF 전환과 INT/EXT 전환은 각각 5 ms에 걸쳐 적용됩니다. 필터는 검출 경로에서만 작동합니다.
- **GR Off**는 DAW 파라미터 목록에서 조작합니다. 감쇠를 끄고도 입력단·감쇠단·출력단의 착색이 남습니다. **Bypass**를 켜면 48샘플 지연을 보정한 원음이 출력됩니다.
- 1.0.2는 0.1.11과 같은 4세대 사용자 프리셋을 저장합니다. 1~3세대 파일은 INT로 열리고 기존 HPF가 있으면 유지됩니다. 이전 파일은 불러오기만 해서는 바뀌지 않습니다.
- [프리셋 구현](../Source/Presets.h)은 플러그인 설정을 저장합니다. 외부 트랙과 버스 연결은 DAW 프로젝트에 저장하세요.
