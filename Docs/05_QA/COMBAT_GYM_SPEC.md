# COMBAT_GYM_SPEC.md — 패링·체간·인살 집중 검증용 컴뱃 짐 명세서

- **담당 부서:** `05_QA` (협업: `02_Tech`, `01_Design`)
- **적용 시점:** Phase 3 진입 직전 (대검기사 1vs1 코어 루프 검증 및 Phase 4 2인 협동 확장 대비)
- **참조 문서:** `AGENTS.md`, `Docs/01_Design/COMBAT_AND_BOSS.md`, `Docs/02_Tech/GAS_AND_NETWORK.md`, `ActionGame_prototype/Config/DefaultGameplayTags.ini`

---

## 0. AI 에이전트(Antigravity) 작업 규칙

1. **바이너리 수정 금지:** `.uasset`, `.umap` 파일은 직접 생성·수정하지 않는다.
2. **산출물 범위:**
   - `UCombatDebugComponent`의 C++ 뼈대 코드 작성 (`Debug/CombatDebugComponent.h`, `.cpp`)
   - `Config/DefaultGameplayTags.ini`에 누락된 디버그/보스 상태 태그 패치
   - 개발자가 UE5 에디터에서 그대로 조립할 수 있는 `L_CombatGym`, `GM_CombatGym`, `IMC_CombatGymDebug` 설정 가이드(`Docs/05_QA/COMBAT_GYM_SETUP_GUIDE.md`) 제공
3. **GAS 원칙 준수:** 디버그 기능(체간 강제 증가, 무적, 초기화)이라도 캐릭터 변수를 직접 덮어쓰지 않고 반드시 **GAS `GameplayEffect` 및 `GameplayTag`**를 경유한다.

---

## 1. 레벨 구성 (`L_CombatGym`)

화려한 배경과 포스트 프로세스를 배제하고, 거리·프레임·판정만 수치로 확인하는 그레이박스 테스트 레벨이다.

### 필수 배치 요소
- **바닥:** `1m × 1m` 그리드 머티리얼이 적용된 평면 (공격 사거리, 회피 거리, 패링 넉백 거리 측정용)
- **조명:** 중립 주광(Neutral Lighting), 안개·비네팅·어두운 포스트 프로세스 비활성화 (선딜 동작 및 색상 신호 시인성 확보)
- **카메라:** 본 게임과 동일한 고정 쿼터뷰 카메라 세팅 유지
- **스폰 포인트:** `PlayerStart` 2개를 나란히 배치 (Phase 4 2인 리슨 서버 협동 테스트 즉시 전환용)

### 구역 분리
| 구역 | 배치 액터 | 목적 |
| :--- | :--- | :--- |
| **구역 A (패링 샌드백 존)** | 대검기사 1체 (초기 상태: AI 정지) | 제자리에서 지정 패턴만 반복 실행하여 패링 윈도우·히트스톱·타격감 검증 |
| **구역 B (실전 스파링 존)** | 대검기사 1체 (초기 상태: AI 활성) | 거리 유지, 어그로 전환, 3종 패턴 연계 및 실전 전투 루프 검증 |

---

## 2. 입력 매핑 컨텍스트 (`IMC_CombatGymDebug`)

본 게임 조작키(`WASD`, `Space`, `LMB`, `RMB`, `F`)와 충돌하지 않도록 숫자키와 펑션키로 분리한다.  
**적용 조건:** `GM_CombatGym` 게임모드가 활성화된 경우에만 `PlayerController`의 `BeginPlay`에서 `AddMappingContext(IMC_CombatGymDebug, Priority=10)`로 주입한다.

### Input Action (`IA_Debug_*`) 목록
| Input Action 이름 | 바인딩 키 | 트리거 | 기능 설명 |
| :--- | :---: | :---: | :--- |
| `IA_Debug_Pattern1` | `1` | Pressed | 타겟 대검기사 **패턴 1(느린 내려찍기)** 즉시 강제 실행 |
| `IA_Debug_Pattern2` | `2` | Pressed | 타겟 대검기사 **패턴 2(빠른 2연속 베기)** 즉시 강제 실행 |
| `IA_Debug_Pattern3` | `3` | Pressed | 타겟 대검기사 **패턴 3(가드 불가 붉은 찌르기)** 즉시 강제 실행 |
| `IA_Debug_AutoLoop` | `4` | Pressed | 마지막 실행 패턴 **자동 반복 토글** (기본 2.0초 간격) |
| `IA_Debug_ToggleAI` | `F1` | Pressed | 보스 AI 정지 / 재개 토글 (샌드백 모드 전환) |
| `IA_Debug_Slomo` | `F2` | Pressed | 전역 시간 배속 순환 (`1.0x` → `0.5x` → `0.25x` → `1.0x`) |
| `IA_Debug_DrawHitbox` | `F3` | Pressed | 무기 트레이스 및 판정 박스 `DrawDebug` 표시 토글 |
| `IA_Debug_Posture90` | `F5` | Pressed | 보스 체간을 **최대치의 90%**로 즉시 세팅 (1회 패링 후 그로기 테스트용) |
| `IA_Debug_Posture100` | `F6` | Pressed | 보스 체간을 **100%(즉시 그로기)**로 세팅 (`F` 인살 반복 테스트용) |
| `IA_Debug_GodMode` | `F7` | Pressed | 플레이어 무적 태그(`State.Debug.GodMode`) 토글 |
| `IA_Debug_ResetAll` | `F8` | Pressed | 플레이어·보스 위치, 체력, 체간, 활성 GAS 태그 전원 초기화 |

> **참고:** UE5 기본 내장 **Gameplay Debugger**는 작은따옴표(`'`) 키로 호출하여 GAS 어트리뷰트 및 리플리케이션 상태를 실시간 확인한다.

---

## 3. 디버그 컴포넌트 (`UCombatDebugComponent`) 명세

본 게임 캐릭터 클래스(`AActionGame_prototypeCharacter` / `BP_ThirdPersonCharacter`)의 오염을 막기 위해 모든 디버그 로직은 독립된 `ActorComponent`로 분리하고, **`GM_CombatGym`의 전용 PlayerController에만 부착**한다.

### 3.1 핵심 프로퍼티
- `TargetBossRef` (`AActionBossCharacter*`): 현재 디버그 명령을 받을 대검기사 참조 (레벨 내 가장 가까운 보스 자동 탐색)
- `LastExecutedPatternIndex` (`int32`): `4`번 키 자동 반복용 마지막 패턴 번호
- `AutoLoopInterval` (`float`, 기본값 `2.0f`): 자동 반복 주기(초)
- `bIsAutoLoopActive` (`bool`): 자동 반복 활성화 여부
- `SlomoSteps` (`TArray<float>`, 기본값 `{1.0f, 0.5f, 0.25f}`): 슬로우 모션 단계
- `bDrawDebugShapes` (`bool`, 기본값 `true`): 히트박스/트레이스 시각화 여부

### 3.2 핵심 기능 요구사항
1. **패턴 강제 실행 (`TriggerBossPattern(int32 Index)`):**
   - 보스의 현재 몽타주/어빌리티를 중단하고 지정된 패턴(`SlowOverhead`, `FastDoubleSlash`, `RedThrust`)을 즉시 실행한다.
   - `bIsAutoLoopActive`가 켜져 있으면 `FTimerHandle`로 `AutoLoopInterval`마다 재호출한다.
2. **GAS 기반 체간 강제 세팅 (`SetBossPostureRatio(float Ratio)`):**
   - 보스의 `AbilitySystemComponent(ASC)`에 `GE_Debug_SetPosture` (Instant GameplayEffect, SetByCaller `Data.Debug.SetPosture`로 목표 체간량 전달)를 적용한다.
   - 체간 100% 도달 시 실제 전투와 동일한 경로(`UActionAttributeSet::PostGameplayEffectExecute` → `EnterPostureBroken`)로 `State.PostureBroken` / `Boss.State.Groggy` 태그 및 그로기 상태가 트리거되는지 검증한다.
3. **전원 초기화 (`ResetCombatGym()`):**
   - 플레이어와 보스를 초기 스폰 Transform으로 이동시킨다.
   - 양측 ASC에 `GE_Debug_FullReset` 적용 (체력 100%, 체간 0%, 진행 중인 어빌리티 캔슬, 상태 이상 태그 제거).

### 3.3 화면 디버그 시각화 (HUD / PrintString / DrawDebug)
`bDrawDebugShapes == true`일 때 아래 정보를 화면 및 월드에 출력한다.
- **좌측 상단 실시간 모니터:**
  - 보스 체간: `Posture: {Current} / {Max} (Recovery Delay: {Timer}s)`
  - 플레이어 활성 태그: `State.Deflecting`, `State.Guarding`, `State.Invulnerable`, `State.Debug.GodMode` 등
  - 보스 활성 태그: `Boss.State.Windup`, `Boss.State.Active`, `Boss.State.Groggy`, `State.PostureBroken`
- **패링 판정 오차 로그 (판정 발생 시 2초간 출력):**
  - 성공 시: `[PARRY SUCCESS] Remaining Window: {0.00}s` (녹색)
  - 실패 시: `[PARRY FAIL] Early/Late Offset: {±0.00}s` (적색)
- **무기 판정 컬러 코딩 (`DrawDebugCapsule` / `DrawDebugSphere`):**
  - 노란색: 선딜 구간 (`Boss.State.Windup`)
  - 빨간색: 타격 판정 활성 구간 (`Boss.State.Active`)
  - 초록색: 패링 성공 지점 (0.5초간 잔상 유지)

---

## 4. 에디터 조립 순서 (개발자 실행 체크리스트)

- [x] `L_CombatGym` 레벨 생성 및 1m 그리드 바닥, 중립 조명, `PlayerStart` 2개 배치
- [x] `GM_CombatGym` 게임모드 생성 (기본 Pawn: `집행자`, 전용 PlayerController `PC_CombatGym` 연결)
- [x] `IMC_CombatGymDebug` 및 `IA_Debug_*` 11종 생성 후 단축키 바인딩
- [x] `UCombatDebugComponent` 부착 및 `GE_Debug_SetPosture`, `GE_Debug_FullReset` 생성
- [x] 구역 A(AI 정지 대검기사), 구역 B(AI 활성 대검기사) 배치 후 `F1`~`F8` 동작 확인

---

## 5. 완료 기준 (Definition of Done)

- [x] `1`번 키 입력 시 대검기사 패턴 1이 즉시 실행되고, `4`번 키로 2초 간격 반복 패링 테스트가 가능하다.
- [x] `F2` 슬로우 모션(`0.50x / 0.25x`) 상태에서 보스 칼날의 노랑/빨강 검 소켓 판정 박스와 플레이어 패링 윈도우 타이밍을 육안으로 대조할 수 있다.
- [x] `F5`(체간 90%) → 패링 1회 → 그로기 전환 → `F` 인살까지 끊김 없이 실행되고, `F8`로 1초 만에 초기 상태로 복귀된다.
- [x] 본 게임 레벨(`Lvl_ThirdPerson`)에서는 `IMC_CombatGymDebug`가 로드되지 않아 디버그 키가 전혀 작동하지 않는다.
