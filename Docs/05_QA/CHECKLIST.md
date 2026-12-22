# UE5 대검기사 프로토타입 제작 체크리스트 (QA팀 기준 문서)

> **진행 원칙:** 2단계부터 PIE를 `Number of Players: 2` / `Play As Listen Server`로 설정해 각 기능을 만들 때마다 2인 멀티플레이 동기화를 함께 검증한다.

## 1단계: 세팅
- [ ] 1. UE5 설치(Visual Studio 2026 Build Tools 포함) 및 Third-Person 기반 C++ 프로젝트 생성 (카메라 쿼터뷰 고정)
- [x] 2. 프로젝트 폴더 최상단에 `GAME_SPEC.md` (및 `AGENTS.md`) 파일 저장
- [ ] 3. GAS 플러그인 활성화, 최소 C++ 뼈대(`AbilitySystemComponent`, `AttributeSet`) 구성 및 `Config/DefaultGameplayTags.ini` 적용 확인

## 2단계: 플레이어 핵심 액션 (MVP: 집행자)
- [ ] 4. WASD 이동 + Space 그림자 스텝(0.2초 무적) 구현
- [ ] 5. LMB 기본 공격 3단 콤보 구현 (`AM_` 몽타주 재생)
- [ ] 6. RMB 패링(`GA_Deflect`) 구현 - 공격 중 즉시 캔슬 및 0.2초 완벽 패링
- [ ] 7. 패링 성공 연출 추가 (금속음 + 스파크 + 0.05초 로컬 히트스톱)

## 3단계: 대검기사 보스 (및 MVP 일반 몬스터 2종)
- [ ] 8. 대검기사 임시 캐릭터(마네킹 확대) 및 체간(Posture) 게이지 UI 배치
- [ ] 9. 대검기사 패턴 3종 제작 (내려찍기, 빠른 2연타, 붉은 찌르기)
- [ ] 10. 체간 100% 시 F키 인살(처형) 판정 및 1인 잠금(Lock) 구현

## 4단계: 멀티플레이 검증
- [ ] 11. 2인 리슨 서버(Play as Listen Server) 접속 및 전투 동기화 최종 테스트
- [ ] 12. 빈사 상태 및 아군 2초 상호작용 부활 기능 테스트
