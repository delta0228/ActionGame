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
