# UE5 대검기사 프로토타입 제작 체크리스트 (QA팀 기준 문서)

> **진행 원칙:** 2단계부터 PIE를 `Number of Players: 2` / `Play As Listen Server`로 설정해 각 기능을 만들 때마다 2인 멀티플레이 동기화를 함께 검증한다.

## 1단계: 세팅
- [x] 1. UE5 설치(Visual Studio 2026 Build Tools 포함) 및 Third-Person 기반 C++ 프로젝트 생성 (`ActionGame_prototype`, 쿼터뷰 카메라 고정 완료)
- [x] 2. 프로젝트 폴더 최상단에 `GAME_SPEC.md` (및 `AGENTS.md`) 파일 저장
- [x] 3. GAS 플러그인 활성화(`GameplayAbilities`), 최소 C++ 뼈대(`UActionAbilitySystemComponent`, `UActionAttributeSet`) 구성 및 `Config/DefaultGameplayTags.ini` 적용 완료

## 2단계: 플레이어 핵심 액션 (MVP: 집행자)
- [x] 4. WASD 쿼터뷰 이동 + Space 그림자 스텝(0.3초 쿨, 0.2초 무적) 구현 (`UGA_QuickStep`)
- [x] 5. LMB 기본 공격 3단 콤보 구현 (커서 회전 보정, 0.18초 입력 버퍼링, `UGA_BasicAttack`) — *향후 `AM_` 몽타주 슬롯 연결 가능*
- [x] 6. RMB 패링(`UGA_Deflect`) 구현 - 공격 중 즉시 캔슬(비대칭 캔슬) 및 0.2초 완벽 패링 (`R` 공명 시 0.32초)
- [x] 7. 패링 성공 연출 추가 (금색 스파크 + 0.06초 로컬 히트스톱 + 방향성 카메라 쉐이크 + 사운드 레이어링 슬롯/피치 변주)

## 3단계: 대검기사 보스 (및 MVP 확장 준비)
- [x] 8. 대검기사 보스(`AActionBossCharacter`, **Paragon: Greystone Dragonlord** AAA 스켈레탈 메쉬·AnimBP·사망/그로기 모션) 및 집행자(**Paragon: Kwang Rosewood**) + 다크 판타지 HUD(`AActionHUD`) 배치
- [x] 9. 대검기사 패턴 3종 제작 (느린 내려찍기, 빠른 2연타, 가드 불가 붉은 찌르기 + 실제 Paragon VFX/사운드)
- [x] 10. 체간 100% 시 F키 인살(처형) 판정 및 서버 1인 잠금(Lock) 구현 (`UGA_Execute`)

## 4단계: 멀티플레이 검증 (에디터 PIE 실전 테스트)
- [ ] 11. 2인 리슨 서버(`Players: 2`, `Play As Listen Server`) 접속 및 전투/패링/체간/인살 Lock 동기화 실전 테스트
- [ ] 12. 빈사 상태 및 아군 `F`키 2초 홀드 상호작용 부활 기능 실전 테스트 (C++ 로직 구현 완료, 2인 PIE 검증 대기)
