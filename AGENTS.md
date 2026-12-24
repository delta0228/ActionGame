# AGENTS.md (Antigravity 총괄 디렉터 지침)

## 1. 프로젝트 개요 및 부서별 기준 문서
- **마스터 요약:** [GAME_SPEC.md](GAME_SPEC.md)
- **마일스톤 로드맵:** [ROADMAP.md](ROADMAP.md) (개발 순서, 3대 핵심 원칙, M1~M4 통과 기준 Gate)
- **[기획팀] `Docs/01_Design/`:** `COMBAT_AND_BOSS.md` (코어 루프, 스킬 4종, 대검기사 패턴, 확장 로드맵)
- **[개발/네트워크팀] `Docs/02_Tech/`:** `GAS_AND_NETWORK.md` (GAS 구조, 서버 권한, 클라이언트 예측, 히트스톱/캔슬 규칙)
- **[아트/애니팀] `Docs/03_Art_Anim/`:** `ANIMATION_GUIDE.md` (MVP 애니메이션 19종, 선딜/타격 커브, 색상 코딩)
- **[사운드/UI팀] `Docs/04_Sound_UI/`:** `SOUND_AND_GAMEFEEL.md` (사운드 레이어링, 카메라 쉐이크, 시인성/HUD)
- **[QA팀] `Docs/05_QA/`:** `CHECKLIST.md` (프로토타입 진행 체크리스트 및 멀티플레이 검증 기준)

## 2. 부서별 작업 규칙 (필수)
1. **컨텍스트 집중:** 특정 작업을 수행할 때는 해당 부서의 문서만 우선 참조해 불필요한 규칙 충돌을 막는다. (단, 기획과 기술 수치가 충돌할 경우 즉시 사용자에게 보고한다.)
2. **바이너리 파일(.uasset, .umap) 직접 수정 금지:** 블루프린트나 맵 파일은 직접 수정하지 않고 `Config/*.ini`, `Data/*.csv`, C++ 최소 유틸리티, 에디터 자동화 Python 스크립트, 또는 단계별 블루프린트 가이드(`Docs/02_Tech/*_Guide.md`)로 제공한다.
3. **멀티플레이 원칙:** 모든 데미지·체간·처형 권한(Lock)은 서버(Server Authority) 기준으로 검증하고, 패링/스텝의 모션·사운드·스파크는 클라이언트 예측(Local Predicted)으로 분리한다.
4. **히트스톱 원칙:** `GlobalTimeDilation` 대신 공격자/피격자 개별 `CustomTimeDilation` 또는 `Montage_SetPlayRate`를 사용한다.
5. **진행 관리:** 작업 하나가 끝날 때마다 `Docs/05_QA/CHECKLIST.md`의 해당 항목을 `[x]`로 업데이트한다.
