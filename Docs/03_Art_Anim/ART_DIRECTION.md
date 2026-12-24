# ART_DIRECTION.md — ActionGame 다크 판타지 룩뎁(Look-Dev) 및 물리 연출 기준서

- **담당 부서:** `03_Art_Anim` (협업: `02_Tech`, `04_Sound_UI`)
- **적용 시점:** M3 (Look-Dev & 물리 폴리싱)
- **목표 레퍼런스:** *Netherworld Covenant* (고딕 다크 판타지) + *세키로* (명쾌한 공방 시인성)

---

## 1. 색상 팔레트 & 대비 설계 (4-Tier Value Hierarchy)

어두운 쿼터뷰 난전(2~4인 협동 포함)에서 배경이 캐릭터와 공격 궤적을 집어삼키지 않도록 **명도·채도 4계층 분리**를 강제한다.

| 계층 | 대상 | 대표 HEX / Linear Color | 채도·명도 원칙 |
| :--- | :--- | :--- | :--- |
| **Tier 1 (배경)** | 젖은 고딕 석재 바닥, 아치, 석상, 수도원 | `#1A1E28` ~ `#2D3342` (저채도 차가운 슬레이트 블루) | 명도 15~28%, 낮은 채도로 배경 소음 억제 |
| **Tier 2 (환경광)** | 달빛 림라이트 + 횃불 화로 바운스 | 달빛 `#7AB4FF` / 횃불 `#FF7A24` | 차가운 배경 + 따뜻한 포인트광의 보색 깊이감 |
| **Tier 3 (캐릭터)** | 플레이어(집행자/사냥꾼/사제), 보스, 몬스터 | 짙은 철갑 + 은백색 엣지 하이라이트 / 보스 망토 크림슨 `#7A1418` | 달빛 림라이트로 쿼터뷰 실루엣 즉시 판별 |
| **Tier 4 (전투 신호)** | 패링 스파크, 회피 잔상, 가드 불가 경고, 체간 바 | **금색 `#FFD23F`**, **시안 `#2EE6FF`**, **진홍 `#FF1E22`**, **보라 `#A040FF`** | 최고 명도·고채도 + Additive Bloom으로 0.05초 내 인지 |

---

## 2. 라이팅 & 포스트 프로세스 기준 (`AActionArenaEnvironment`)

- **Key Light (Cold Moonlight Directional):** Intensity `2.4`, Color `(0.48, 0.68, 1.0)`, Pitch `-44°`, Yaw `-38°` — 모든 갑옷·칼날 상단에 차가운 은빛 림라이트 생성
- **Fill Light (Cathedral SkyLight):** Intensity `0.45`, Color `(0.26, 0.36, 0.58)` — 그림자가 완전 검정으로 뭉개지지 않게 최소 디테일 유지
- **Accent Lights (Flickering Stone Braziers):** Color `(1.0, 0.46, 0.14)`, Radius `650uu`, 동적 플리커(Sin 2중 합성) — 젖은 돌바닥 스페큘러 반사 극대화
- **Atmospheric Fog (`ExponentialHeightFog`):** Density `0.028`, Inscattering `(0.032, 0.052, 0.092)`, StartDistance `580uu` — 전투 영역은 선명하게, 외곽 아치/폐허만 신비로운 깊이감 부여
- **Filmic Post-Process:**
  - `BloomIntensity = 0.72`, `BloomThreshold = 1.35` (스파크·붉은 경고만 빛나고 바닥은 안 날림)
  - `VignetteIntensity = 0.48` (시선을 중앙 공방에 집중)
  - `ColorContrast = (1.10, 1.11, 1.14)`, `ColorSaturation = (0.94, 0.96, 1.04)`
  - `ColorGain = (1.02, 1.01, 1.05)` (차가운 고딕 톤 + 따뜻한 불꽃 대비)

---

## 3. 물리 반동(Physical Animation) & 세컨더리 모션 규칙

### 3.1 Physical Animation 피격 반동 (M3 핵심)
- **적용 대상:** `AActionBossCharacter`, `AActionGame_prototypeCharacter`, `AActionEnemyCharacter`
- **본 범위:** 상체 척추(`spine_01`) 이하 본에만 `UPhysicalAnimationComponent` 적용 (하체 이동·루트 캡슐은 100% 애니메이션 유지로 미끄러짐·넘어짐 버그 0건)
- **프로파일 수치:** `OrientationStrength = 900`, `AngularVelocityStrength = 120`, `PositionStrength = 500`, `VelocityStrength = 80`
- **충격 임펄스 감쇠:**
  - 일반 피격 시: 상체 Physics Blend Weight `0.38` → `0.22초`에 걸쳐 `0.0`으로 선형 감쇠 + 타격 방향 물리 임펄스 적용
  - 완벽 패링(Deflect) 튕겨냄 시: 보스 상체/검팔 Physics Blend Weight `0.55` → `0.32초` 감쇠 + 강한 반발 임펄스 (실제 칼이 튕겨나가는 무게감!)

### 3.2 스미어 프레임 & 파편 세컨더리 모션
- **칼날 스미어 아크 (`EActionVFXKind::BladeSmear`):** 기본 공격 콤보, `Q` 간파 베기, 보스 내려찍기·횡베기 시 칼날 궤적을 따라 초고속 블룸 아크 잔상(`0.14초` 수명) 생성
- **석재/불꽃 파편 버스트 (`EActionVFXKind::StoneDebris`):** 보스 내려찍기·처형(`F`) 적중 시 바닥에서 방사형으로 튀어 오르는 다중 물리 포물선 불꽃/석재 파편 연출

---

## 4. VFX 색상 코딩 (전투 가독성 절대 규칙)
- **은백/금색:** 패링 가능 일반 공격 궤적 & 완벽 패링 스파크
- **진홍색(Crimson):** 가드·패링 불가 위험 공격 (`RedThrust`, 대사제 저주파) → `Space` 회피 유도
- **시안(Cyan):** `Space` 그림자 스텝 무적 잔상 & `Q` 간파 베기 돌진
- **보라(Abyssal Violet):** `E` 심연의 사슬 & 대사제 암흑 투사체 (패링 반사 가능!)
