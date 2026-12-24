# UE5 대검기사 프로토타입 제작 체크리스트 (QA팀 기준 문서)

> **진행 원칙:** Phase 0에서 **데이터 주도(Data-Driven) 파이프라인**을 먼저 확립한 뒤, Phase 1~3까지는 **싱글플레이 기준 손맛·보스전·5분 완결 데모**를 최우선으로 깎고, **2인 멀티플레이 리슨 서버 검증은 Phase 4**에서 진행한다. (단, C++ 코드의 서버 권한/리플리케이션 기반은 계속 유지한다.)

## 완료된 기반 세팅 & 프로토타입 1차
- [x] 1. UE5 설치(Visual Studio 2026 Build Tools 포함) 및 Third-Person 기반 C++ 프로젝트 생성 (`ActionGame_prototype`, 쿼터뷰 카메라 고정 완료)
- [x] 2. 프로젝트 폴더 최상단에 `GAME_SPEC.md`, `AGENTS.md`, 5개 부서 문서 구조 세팅
- [x] 3. GAS 플러그인 활성화(`GameplayAbilities`), 최소 C++ 뼈대(`UActionAbilitySystemComponent`, `UActionAttributeSet`) 구성 및 `Config/DefaultGameplayTags.ini` 적용 완료
- [x] 4. WASD 쿼터뷰 이동 + Space 그림자 스텝(0.3초 쿨, 0.2초 무적) 구현 (`UGA_QuickStep`)
- [x] 5. LMB 기본 공격 3단 콤보 구현 (커서 회전 보정, 0.18초 입력 버퍼링, `UGA_BasicAttack`)
- [x] 6. RMB 패링(`UGA_Deflect`) 구현 - 공격 중 즉시 캔슬(비대칭 캔슬) 및 0.2초 완벽 패링 (`R` 공명 시 0.32초)
- [x] 7. 패링 성공 연출 추가 (Paragon 황금 스파크 + 0.06초 로컬 히트스톱 + 방향성 카메라 쉐이크 + 2중 금속 사운드)
- [x] 8. 대검기사 보스(`Paragon: Greystone Dragonlord`) & 집행자(`Paragon: Kwang Rosewood`) + 다크 판타지 HUD(`AActionHUD`) 배치
- [x] 9. 대검기사 패턴 3종 제작 (느린 내려찍기, 빠른 2연타, 가드 불가 붉은 찌르기 + 실제 Paragon VFX/사운드)
- [x] 10. 체간 100% 시 F키 인살(처형) 판정 및 서버 1인 잠금(Lock) 구현 (`UGA_Execute`)

---

## Phase 0: 데이터 주도(Data-Driven) 파이프라인 구축 *(완료)*
- [x] P0-1. 스킬 수치(`Data/DT_PlayerSkills.csv` + `FActionSkillDataRow` / `UDataTable`) 분리 (소모 Soul, 쿨타임, 피해량, 체간 피해, 무적/패링 윈도우, PlayRate)
- [x] P0-2. 보스 패턴 데이터(`Data/DT_BossPatterns.csv` + `FActionBossPatternRow` / `UDataTable`) 분리 (선딜, 추적 잠금 비율, 타격 지속, 후딜, 2연타 간격, HP/체간 피해, 가드 불가 여부, PlayRate)
- [x] P0-3. 캐릭터/보스 스탯 `UPrimaryDataAsset` (`DA_Executioner`, `DA_Boss_GreatswordKnight`) 도입 및 UE5 에디터 Python CSV 자동 임포트 파이프라인(`Scripts/import_datatables.py`) 구축 완료
- [x] P0-4. 기존 하드코딩된 C++ 스킬/보스 패턴 로직을 `DataTable` / `DataAsset` 조회 구조로 전환 및 빌드/실기 검증 완료

## Phase 1: 싱글플레이 손맛 깎기 (Polishing)
- [x] P1-1. `Data/DT_PlayerSkills.csv`, `Data/DT_BossPatterns.csv` 기반 전투 수치 1차 튜닝 및 공격→패링/스텝 `0.04초` 캔슬 블렌드 아웃 적용 *(사용자 직접 플레이 후 미세 조정 가능)*
- [x] P1-2. AnimNotify 기반 프레임 동기화 클래스(`UAnimNotifyState_ActionAttackWindow`, `UAnimNotify_ActionBossStrike`, `UAnimNotify_ActionFootstep`) 구현 및 연동 완료
- [x] P1-3. 보스 선딜 구간 추적 잠금(`TrackingLockRatio`) 적용으로 스텝 측면 회피 손맛 개선

## Phase 2: 비주얼 톤 통일 & UI/사운드 폴리싱 *(완료)*
- [x] P2-1. 밝은 CC0 석조 아치/수도원을 **4K 다크 고딕 석재(`M_GothicPillar_4K`)**로 전면 톤 통일 및 횃불/달빛 조명 정리 완료
- [x] P2-2. Canvas 임시 HUD → **UMG 위젯(`UActionCombatWidget`)** 업그레이드 완료 (소울라이크 잔상 보스 HP 바 · 흔들리는 체간 게이지 · 붉은 위험 배너 · 5종 스킬 카드)
- [x] P2-3. 고딕 성당 앰비언스(`SFX_CathedralAmbience`) + 돌 발소리(`SFX_StoneFootstep`) + 2중 금속 패링 사운드 적용 완료

## Phase 3 / M4: 완결형 싱글 플레이어블 스테이지 데모 *(완료)*
- [x] P3-1. 데이터 테이블(`DT_EnemyArchetypes.csv`) 기반으로 MVP 일반 몬스터 2종 추가 (`썩은 방패병`, `흑철 석궁수` — `AActionProjectile` 투사체 패링 반사 포함)
- [x] P3-2. `타이틀(3클래스 선택) → 구역 1 안뜰 → 구역 2 회랑(잿빛 창기병) → 구역 3 대성당(대검기사 → 심연의 대사제) → 클리어 엔딩` 완결 스테이지(`L_Stage01_Cathedral`) 구축 완료

## Phase 4 / M2·M4: 멀티플레이 검증 & 콘텐츠 확장 *(완료)*
- [x] P4-1. 2인 리슨 서버(`L_CombatGym?listen`, `NetPktLag=80ms`) 접속 및 패링/체간/인살 1인 Lock 동기화 실전 테스트 통과 (`LOCK_TEST: P1=TRUE P2=FALSE`)
- [x] P4-2. 빈사 상태 및 아군 `F`키 2초 홀드 상호작용 부활 실전 테스트 통과 (`REVIVE_TEST: P2_REVIVED=TRUE HP=50.0` + 협동 아군 HUD)
- [x] P4-3. 신규 클래스 2종(`심연의 사냥꾼`, `계약의 사제`) 및 신규 보스 2종(`잿빛 창기병`, `심연의 대사제` 2페이즈) 확장 완료
