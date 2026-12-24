# GAME_SPEC: [게임 가제 입력]

## 1. 프로젝트 개요
- **장르 / 플랫폼:** PC 3D 멀티플레이 액션 RPG
- **카메라 시점:** 쿼터뷰 / 아이소메트릭 (위에서 내려다보는 시점, Third-Person 템플릿에서 카메라 각도 고정 권장)
- **레퍼런스:** Netherworld Covenant (다크 판타지 협동) + 세키로 (스피디한 공방·패링·체간)
- **개발 엔진:** Unreal Engine 5 (블루프린트 메인, GAS 기반)
- **개발 규모:** 1인 개발 (리슨 서버 기반 2~4인 협동, MVP는 2인 기준)

## 2. 부서별 상세 문서
- **[로드맵]** [ROADMAP.md](ROADMAP.md) — 3대 핵심 개발 원칙(Greybox First · 단계적 물리 적용 · AI 협업 모드) 및 M1~M4 마일스톤 Gate
- **[기획팀]** [COMBAT_AND_BOSS.md](Docs/01_Design/COMBAT_AND_BOSS.md) — 코어 루프, 조작/리소스, 코어 스킬 4종, 대검기사 보스 패턴, 콘텐츠 확장 로드맵
- **[개발/네트워크팀]** [GAS_AND_NETWORK.md](Docs/02_Tech/GAS_AND_NETWORK.md) — GAS 구조, 서버 권한, 클라이언트 예측, 히트스톱·캔슬·네이밍 규칙
- **[아트/애니팀]** [ANIMATION_GUIDE.md](Docs/03_Art_Anim/ANIMATION_GUIDE.md) — MVP 필수 애니메이션 19종, 선딜/타격 커브, 색상 코딩
- **[사운드/UI팀]** [SOUND_AND_GAMEFEEL.md](Docs/04_Sound_UI/SOUND_AND_GAMEFEEL.md) — 사운드 레이어링, 방향성 카메라 쉐이크, 시인성/HUD 원칙
- **[QA팀]** [CHECKLIST.md](Docs/05_QA/CHECKLIST.md) — 프로토타입 체크리스트 및 멀티플레이 검증 시나리오
