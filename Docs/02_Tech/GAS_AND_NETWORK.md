# GAS_AND_NETWORK (개발/네트워크팀 기준 문서)

## 1. 멀티플레이 및 권한 원칙
- **서버 권한 (Server Authority):** 모든 데미지 계산, 체간(Posture) 증감, 영혼(Soul) 변동, 빈사/부활 판정, 처형 권한(1인 Lock)은 서버에서 최종 검증 및 확정한다.
- **클라이언트 예측 (Local Predicted):** 패링(`RMB`)·그림자 스텝(`Space`) 입력 시 로컬 클라이언트에서 모션·사운드·스파크를 즉시 재생해 지연(Latency) 없는 조작감을 유지한다.
- **Gameplay Tags 기준:** `Config/DefaultGameplayTags.ini`에 정의된 `Ability.*`, `State.*`, `Debuff.*` 태그를 사용한다.

## 2. 히트스톱 및 피격 처리 규칙 (멀티플레이 안전)
- **전역 시간 정지 금지:** `GlobalTimeDilation`을 쓰면 협동 중인 다른 파티원 화면까지 같이 멈춰 이질감이 생기므로 사용을 금지한다.
- **개별 히트스톱 (Local Hitstop):** 반드시 **공격자와 피격자의 `CustomTimeDilation` 또는 `Montage_SetPlayRate`**를 `0.04~0.06초` 동안 `0.05` 수준으로 낮췄다가 복구하는 방식으로 처리한다.
- **타격 강도별 차등 적용:**
  - **일반 공격 적중:** `~0.03초` 히트스톱 + 가벼운 히트 플래시(머티리얼 발광) + 작은 스파크.
  - **완벽 패링(`State.Deflecting`) / 처형(`F`):** `~0.06초` 히트스톱 + 큰 금색/주황색 스파크 + 짧은 넉백(밀려남) + 강렬한 금속음.

## 3. 조작감(Responsiveness) 기술 규칙
- **입력 버퍼링 (Input Buffering, 약 `0.15~0.2초`):**
  - 공격이나 스텝 동작이 완전히 끝나기 직전에 다음 공격(`LMB`), 패링(`RMB`), 스텝(`Space`) 버튼을 미리 눌러도 입력이 씹히지 않고 동작 종료 프레임에 바로 연계되도록 버퍼를 둔다.
- **비대칭 캔슬 규칙 (Cancel Windows):**
  - **공격 → 패링/스텝:** 애니메이션 어느 구간에서든 즉시 캔슬 허용 (스피디한 공방의 핵심).
  - **공격 → 공격:** 타격 판정이 끝난 뒤(후딜레이 구간)에만 다음 콤보로 연결되게 제한하여 난타 시 리듬감을 유지한다.
- **공격 중 회전 보정 (Rotation Assist):**
  - 쿼터뷰에서 헛손질을 줄이기 위해, 기본 공격이나 `Q` 간파 베기 발동 첫 프레임에 마우스 커서 방향 또는 가장 가까운 락온 대상으로 캐릭터가 즉시 회전하도록 처리한다.
- **짧은 블렌드 인 (Blend In Time):**
  - 패링(`AM_Deflect`)과 그림자 스텝(`AM_QuickStep`) 몽타주는 `Blend In Time`을 **`0.05초` 이하**로 설정해 입력 지연 느낌을 최소화한다.

## 4. 에셋 네이밍 및 구현 원칙
- **에셋 접두사 규칙:**
  - `BP_`: 블루프린트 클래스
  - `GA_`: Gameplay Ability
  - `GE_`: Gameplay Effect
  - `AM_`: Animation Montage
  - `WBP_`: Widget Blueprint (UI)
- **블루프린트 우선 원칙:** 복잡한 C++ 상속보다 블루프린트 노드 연결 순서와 멀티플레이 동기화(Replication) 주의점을 우선한다.
- **GAS 최소 C++ 뼈대:** `AbilitySystemComponent(ASC)` 및 `AttributeSet`(`HP`, `Posture`, `Soul`) 초기화 등 블루프린트만으로 구성하기 어려운 핵심 뼈대는 최소한의 C++ 클래스로 구현한다.

## 5. 데이터 주도(Data-Driven) 파이프라인 원칙 (Phase 0)
- **하드코딩 금지:** 스킬 쿨타임·영혼 소모·피해량·체간 피해·보스 패턴별 선딜/타격/후딜 타이밍·모션 PlayRate는 C++ 코드에 박아두지 않고 **`Data/*.csv` → `UDataTable` / `UPrimaryDataAsset`**으로 분리한다.
- **AI 고속 밸런싱 & 확장 구조:**
  - `Data/DT_PlayerSkills.csv` (`FActionSkillDataRow`): 기본 콤보 및 4종 코어 스킬(`QuickStep`, `ShadowRush`, `AbyssalHook`, `Resonance`, `Execute`)의 모든 수치·타이밍 관리
  - `Data/DT_BossPatterns.csv` (`FActionBossPatternRow`): 보스별 공격 패턴(선딜, 타격 구간, 2연타 간격, 가드 불가 여부, 데미지/체간, 사거리, PlayRate 커브) 관리
  - `Scripts/import_datatables.py`: CSV 수정 시 UE5 에디터 Python 자동화로 `DataTable` `.uasset`을 즉시 갱신해 C++ 재컴파일 없이 밸런싱 및 신규 클래스/보스 확장 속도를 극대화한다.

## 6. 프로토타입 구현 매핑 (`ActionGame_prototype/Source/ActionGame_prototype/`)
- `Action/ActionCombatData.h` + `Data/DT_PlayerSkills.csv` + `Data/DT_BossPatterns.csv` — Phase 0 데이터 주도 구조체(`FActionSkillDataRow`, `FActionBossPatternRow`, `UActionCharacterConfigDataAsset`) 및 CSV 원본
- `Action/ActionAnimNotifies.h/.cpp` — Phase 1 프레임 동기화 `UAnimNotifyState_ActionAttackWindow`, `UAnimNotify_ActionBossStrike`, `UAnimNotify_ActionFootstep`
- `Action/ActionCombatWidget.h/.cpp` — Phase 2 UMG 위젯 HUD (잔상 보스 HP 바, 흔들리는 체간 바, 붉은 위험 배너, 5종 스킬 카드)
- `Action/ActionGameplayTags.h/.cpp` — `Config/DefaultGameplayTags.ini`와 1:1 일치하는 네이티브 Gameplay Tags
- `Action/ActionAttributeSet.h/.cpp` — 서버 권한 및 리플리케이션 적용 `Health / Posture / Soul`
- `Action/ActionAbilitySystemComponent.h/.cpp` — 태그 기반 어빌리티 활성화 및 즉시 캔슬 지원 ASC
- `Action/ActionGameplayAbilities.h/.cpp` — 7종 GAS 어빌리티 (`UGA_BasicAttack`, `UGA_Deflect`, `UGA_QuickStep`, `UGA_ShadowRush`, `UGA_AbyssalHook`, `UGA_Resonance`, `UGA_Execute`)
- `Action/ActionBossCharacter.h/.cpp` — 대검기사 보스 (패턴 3종, 체간 게이지·그로기, 서버 1인 처형 Lock, 로컬 히트스톱)
- `Action/ActionHUD.h/.cpp` — 다크 판타지 메탈릭 HUD (보스 HP/체간/패턴 경고, 플레이어 리소스/`[SPC][Q][E][R][F]` 스킬 슬롯/부활 바)
- `Action/ActionArenaEnvironment.h/.cpp` — 4K PBR 고딕 성당 폐허 아레나, 횃불/달빛 조명, 시네마틱 PostProcess
- `Action/ActionVFXActor.h/.cpp` — Additive 블룸 3D 이펙트 + 나이아가라 스파크 스포너
- `Scripts/import_highres_art.py`, `Scripts/import_cc0_models.py`, `Scripts/scan_paragon_assets.py` — UE 5.9 공식 에디터 Python 에셋 임포트·머티리얼 생성 자동화 스크립트
- `ActionGame_prototypeCharacter.h/.cpp` — 고정 쿼터뷰 카메라, `0.18초` 입력 버퍼링, 비대칭 캔슬, 커서 회전 보정, 방향성 카메라 쉐이크, 사운드 레이어링 슬롯, 빈사/2초 아군 부활, `-DemoAutoPlay` 실기 데모 드라이버
- `ActionGame_prototypePlayerController.h/.cpp` — 쿼터뷰 마우스 커서 및 지면 투영 조준
- `ActionGame_prototypeGameMode.h/.cpp` — `AActionHUD` 지정 및 서버 시작 시 고딕 아레나 + 대검기사 보스 자동 스폰

