# COMBAT_GYM_SETUP_GUIDE.md — UE5 에디터 컴뱃 짐(`L_CombatGym`) 단계별 조립 가이드

- **대상:** 비전공자·1인 개발자도 클릭 순서대로 따라 할 수 있는 UE 5.9 에디터 조립 매뉴얼
- **기준 명세:** `Docs/05_QA/COMBAT_GYM_SPEC.md`
- **선행 조건:** C++ 컴파일 완료(`UCombatDebugComponent`, `ActionGameplayTags`, `DefaultGameplayTags.ini` 반영 완료) 후 UE 5.9 에디터 실행

> **핵심 원칙:** 본 게임 레벨(`Lvl_ThirdPerson`)과 본 게임 캐릭터 블루프린트(`BP_ThirdPersonCharacter`)는 전혀 건드리지 않습니다. 모든 디버그 기능은 **컴뱃 짐 전용 컨트롤러(`PC_CombatGym`)**와 **전용 게임모드(`GM_CombatGym`)**에만 격리합니다.

---

## 사전 확인 (에디터 실행 직후 1분 점검)

1. UE 5.9 에디터 상단 메뉴에서 **`편집(Edit)` → `프로젝트 세팅(Project Settings)`** 클릭
2. 왼쪽 검색창에 **`Gameplay Tags`** 입력 → `Gameplay Tags` 항목 클릭
3. **`Gameplay Tag List`**에 아래 6개 태그가 자동 등록되어 있는지 확인:
   - `Boss.State.Windup`, `Boss.State.Active`, `Boss.State.Groggy`
   - `State.Debug.GodMode`, `Data.Debug.SetPosture`, `Data.Debug.SetHealth`
4. 콘텐트 브라우저(`Content Browser`)에 작업 폴더 정리:
   - `Content` 폴더 우클릭 → **`새 폴더(New Folder)`** → `CombatGym` 생성
   - `Content/CombatGym` 안에 하위 폴더 3개 생성: `Input`, `GAS`, `Blueprints`

---

## 1단계: `L_CombatGym` 레벨 및 1m 그리드 바닥·구역 A/B 배치

### 1-1. 빈 테스트 레벨 생성 (중립 조명, 어두운 안개 없음)
1. 상단 메뉴 **`파일(File)` → `새 레벨(New Level)`** 클릭
2. 템플릿 중 **`기본(Basic)`** 선택 → **`생성(Create)`** 클릭
   - *참고:* `Basic` 레벨은 중립 주광(`DirectionalLight`, `SkyLight`)과 평평한 바닥이 기본 배치되어 있으며 어두운 안개·비네팅 포스트 프로세스가 없습니다.
3. **`Ctrl + S`** → 저장 경로: `Content/CombatGym`, 이름: **`L_CombatGym`** 입력 후 저장

### 1-2. `1m × 1m` 그리드 바닥 세팅
1. 아웃라이너(`Outliner`)에서 기본 바닥 **`Floor`** 클릭
2. 오른쪽 **디테일(`Details`)** 패널 설정:
   - **Transform → Location:** `X=0, Y=0, Z=0`
   - **Transform → Scale:** `X=40.0, Y=40.0, Z=1.0` *(약 40m × 40m 넓이)*
3. **Materials → Element 0** 드롭다운 클릭 → 검색창에 **`M_PrototypeGrid`** (또는 **`WorldGridMaterial`**) 입력 후 선택
   - *검증 팁:* UE5의 `WorldGridMaterial`은 기본 타일 크기가 100cm(= 1m) 격자이므로 대검기사 사거리(3.4m~4.4m), 그림자 스텝 거리, 패링 넉백 거리를 눈으로 바로 잴 수 있습니다.

### 1-3. `PlayerStart` 2개 나란히 배치 (Phase 4 2인 협동 대비)
1. 기존 `PlayerStart` 선택 → Location을 **`X=-350, Y=-100, Z=100`**, Rotation `Z(Yaw)=0`으로 설정
2. 상단 **`+` (액터 배치) → `기본(Basic)` → `플레이어 스타트(Player Start)`**를 한 개 더 드래그해 배치
3. 두 번째 `PlayerStart` Location을 **`X=-350, Y=100, Z=100`**, Rotation `Z(Yaw)=0`으로 설정

### 1-4. 구역 A(패링 샌드백 존) & 구역 B(실전 스파링 존) 대검기사 배치
1. 콘텐트 브라우저 하단 **`C++ 클래스(C++ Classes)` → `ActionGame_prototype` → `Action`** 폴더 열기
2. **`ActionBossCharacter`**를 뷰포트에 2번 드래그해서 배치합니다:
   - **구역 A (패링 샌드백 존 — AI 정지):**
     - 이름(`Outliner`에서 `F2`로 변경): **`Boss_ZoneA_Sandbag`**
     - Location: **`X=150, Y=0, Z=140`**, Rotation: `Z(Yaw)=180` (플레이어를 정면으로 바라봄)
     - **Details 패널 → `Combat | AI` → `AI Enabled` 체크 해제 (`false`)** ✅
   - **구역 B (실전 스파링 존 — AI 활성):**
     - 이름: **`Boss_ZoneB_Sparring`**
     - Location: **`X=1200, Y=800, Z=140`**, Rotation: `Z(Yaw)=180`
     - **Details 패널 → `Combat | AI` → `AI Enabled` 체크 유지 (`true`)** ✅
3. **`Ctrl + S`**로 레벨 저장

---

## 2단계: 디버그용 GAS `GameplayEffect` 2종 생성 (`Content/CombatGym/GAS/`)

체간 강제 세팅(`F5/F6`)과 전원 초기화(`F8`)가 실제 전투와 동일한 GAS 파이프라인을 타도록 블루프린트 GE 2개를 만듭니다.

### 2-1. `GE_Debug_SetPosture` (보스 체간 강제 세팅용)
1. `Content/CombatGym/GAS` 폴더 우클릭 → **`블루프린트 클래스(Blueprint Class)`**
2. 모든 클래스 검색창에 **`GameplayEffect`** 입력 → 선택 → 이름: **`GE_Debug_SetPosture`**
3. 더블클릭해 열고 오른쪽 **`Class Defaults`**에서 아래 항목만 설정:
   - **Duration Policy:** `Instant`
   - **Modifiers:** `+` 버튼 클릭해 1개 추가 후 펼치기:
     - **Attribute:** `ActionAttributeSet.Posture`
     - **Modifier Op:** `Override` *(덮어쓰기 — 90%/100% 정확 세팅용)*
     - **Modifier Magnitude → Magnitude Calculation Type:** `Set by Caller`
     - **Set by Caller Magnitude → Data Tag:** **`Data.Debug.SetPosture`** 선택
4. 상단 **`컴파일(Compile)`** → **`저장(Save)`**

### 2-2. `GE_Debug_FullReset` (F8 전원 체력 100% + 체간 0% 복구용)
1. 같은 폴더에 `GameplayEffect` 블루프린트 하나 더 생성 → 이름: **`GE_Debug_FullReset`**
2. **`Class Defaults`** 설정:
   - **Duration Policy:** `Instant`
   - **Modifiers:** `+` 버튼 2번 클릭해 2개 추가:
     - **Modifier [0] (체력 100% 복구):**
       - **Attribute:** `ActionAttributeSet.Health`
       - **Modifier Op:** `Override`
       - **Magnitude Calculation Type:** `Set by Caller`
       - **Data Tag:** **`Data.Debug.SetHealth`**
     - **Modifier [1] (체간 0% 초기화):**
       - **Attribute:** `ActionAttributeSet.Posture`
       - **Modifier Op:** `Override`
       - **Magnitude Calculation Type:** `Scalable Float`
       - **Scalable Float Magnitude:** `0.0`
3. 상단 **`컴파일(Compile)`** → **`저장(Save)`**

---

## 3단계: `IMC_CombatGymDebug` 및 `IA_Debug_*` 11종 생성 (`Content/CombatGym/Input/`)

### 3-1. `Input Action` 11종 생성
1. `Content/CombatGym/Input` 폴더 우클릭 → **`입력(Input)` → `입력 액션(Input Action)`** 클릭
2. 아래 11개 이름으로 생성합니다 (Value Type은 모두 기본값 **`Digital (bool)`** 유지):
   - `IA_Debug_Pattern1`
   - `IA_Debug_Pattern2`
   - `IA_Debug_Pattern3`
   - `IA_Debug_AutoLoop`
   - `IA_Debug_ToggleAI`
   - `IA_Debug_Slomo`
   - `IA_Debug_DrawHitbox`
   - `IA_Debug_Posture90`
   - `IA_Debug_Posture100`
   - `IA_Debug_GodMode`
   - `IA_Debug_ResetAll`

### 3-2. `IMC_CombatGymDebug` 생성 및 단축키 바인딩
1. 같은 폴더 우클릭 → **`입력(Input)` → `입력 매핑 컨텍스트(Input Mapping Context)`** → 이름: **`IMC_CombatGymDebug`**
2. 더블클릭해 열고 **`Mappings`** 옆 `+` 버튼으로 11개 항목을 추가해 아래 표대로 연결합니다:

| Input Action | 바인딩 키 (Keyboard) | 기능 |
| :--- | :---: | :--- |
| `IA_Debug_Pattern1` | **`1`** | 패턴 1(느린 내려찍기) 즉시 실행 |
| `IA_Debug_Pattern2` | **`2`** | 패턴 2(빠른 2연속 베기) 즉시 실행 |
| `IA_Debug_Pattern3` | **`3`** | 패턴 3(가드 불가 붉은 찌르기) 즉시 실행 |
| `IA_Debug_AutoLoop` | **`4`** | 마지막 실행 패턴 2초 간격 자동 반복 토글 |
| `IA_Debug_ToggleAI` | **`F1`** | 보스 AI 정지/재개 (샌드백 모드 토글) |
| `IA_Debug_Slomo` | **`F2`** | 슬로우 모션 순환 (`1.0x → 0.5x → 0.25x`) |
| `IA_Debug_DrawHitbox` | **`F3`** | 화면 모니터 및 무기 판정 박스 표시 토글 |
| `IA_Debug_Posture90` | **`F5`** | 보스 체간 90% 세팅 (GAS 경유) |
| `IA_Debug_Posture100` | **`F6`** | 보스 체간 100% 즉시 그로기 (GAS 경유) |
| `IA_Debug_GodMode` | **`F7`** | 플레이어 무적(`State.Debug.GodMode`) 토글 |
| `IA_Debug_ResetAll` | **`F8`** | 위치·체력·체간·GAS 태그 전원 초기화 |

3. **`Ctrl + S`** 저장

---

## 4단계: 전용 컨트롤러(`PC_CombatGym`)와 게임모드(`GM_CombatGym`) 조립

### 4-1. `PC_CombatGym` 생성 및 `UCombatDebugComponent` 부착
1. `Content/CombatGym/Blueprints` 폴더 우클릭 → **`블루프린트 클래스(Blueprint Class)`**
2. 부모 클래스 검색창에 기존 프로젝트 플레이어 컨트롤러인 **`BP_ThirdPersonPlayerController`** (또는 `ActionGame_prototypePlayerController`) 선택 → 이름: **`PC_CombatGym`**
3. `PC_CombatGym`을 열고 좌측 상단 **컴포넌트(`Components`)** 창에서 **`+ 추가(Add)`** 클릭 → **`CombatDebug`** 검색 → **`CombatDebugComponent`** 추가!
4. 추가된 **`CombatDebugComponent`**를 클릭한 뒤, 우측 **디테일(`Details`)** 패널에서 아래 3개 섹션을 드롭다운으로 채워줍니다:
   - **`CombatGym | GAS`:**
     - `GE_Debug_SetPostureClass` → **`GE_Debug_SetPosture`**
     - `GE_Debug_FullResetClass` → **`GE_Debug_FullReset`**
   - **`CombatGym | Input`:**
     - `DebugMappingContext` → **`IMC_CombatGymDebug`**
     - `DebugMappingPriority` → **`10`**
     - `IA_Debug_Pattern1` ~ `IA_Debug_ResetAll` 11개 슬롯에 3단계에서 만든 `IA_Debug_*` 각각 연결
   - *참고:* `UCombatDebugComponent::BeginPlay()`가 자동으로 `IMC_CombatGymDebug`를 주입하고 11개 액션을 바인딩합니다. 원한다면 Event Graph에서 `EnhancedInputAction` 노드를 꺼내 각 `BlueprintCallable` 함수(`TriggerPattern1` 등)를 직접 연결해도 동일하게 동작합니다.
5. **`컴파일(Compile)`** → **`저장(Save)`**

### 4-2. `GM_CombatGym` 생성 (고딕 아레나 스폰 방지 — 순수 그레이박스 유지)
1. `Content/CombatGym/Blueprints` 폴더 우클릭 → **`블루프린트 클래스(Blueprint Class)`**
2. 부모 클래스로 **`GameModeBase`** 선택 → 이름: **`GM_CombatGym`**
   - *중요:* `ActionGame_prototypeGameMode` 대신 순수 `GameModeBase`를 부모로 써야 어두운 고딕 성당 아레나(`AActionArenaEnvironment`)와 추가 보스가 자동 스폰되지 않고, 1단계에서 배치한 1m 그리드 바닥과 구역 A/B 보스만 깔끔하게 유지됩니다!
3. `GM_CombatGym`을 열고 우측 **`Classes`** 항목을 아래처럼 지정:
   - **Default Pawn Class:** **`BP_ThirdPersonCharacter`** *(기존 집행자 캐릭터 그대로 사용)*
   - **Player Controller Class:** **`PC_CombatGym`**
   - **HUD Class:** **`ActionHUD`**
4. **`컴파일(Compile)`** → **`저장(Save)`**

### 4-3. `L_CombatGym` 레벨에 `GM_CombatGym` 오버라이드 연결
1. `L_CombatGym` 레벨이 열린 상태에서 상단 툴바 **`월드 세팅(World Settings)`** 클릭
2. **`Game Mode` → `GameMode Override`** 드롭다운에서 **`GM_CombatGym`** 선택
3. **`Ctrl + S`**로 레벨 저장!

---

## 5단계: 최종 검증 시나리오 (PIE 실행 체크)

`L_CombatGym`에서 **`플레이(Alt + P)`**를 누르고 아래 5가지를 순서대로 확인합니다.

1. **좌측 상단 모니터 확인:** `Boss Posture`, `Player Active Tags`, `Boss Active Tags`가 실시간 출력되는지 확인.
2. **패턴 강제 & 자동 반복 (`1`, `2`, `3`, `4`):** `1`번을 누르면 구역 A 샌드백 보스가 즉시 느린 내려찍기를 시작하고, 노란색(선딜) → 빨간색(타격) 판정 캡슐이 보이는지 확인. `4`번으로 2초 간격 반복 패링 테스트.
3. **슬로우 모션 판정 대조 (`F2`):** `F2`를 2번 눌러 `0.25x` 배속에서 빨간 판정 구간과 `RMB` 패링 성공 시 초록 잔상 + `[PARRY SUCCESS] Remaining Window: 0.xx s` 로그 확인.
4. **체간 90% → 패링 1회 → 인살 → 초기화 (`F5` → `RMB` → `F` → `F8`):** `F5`로 체간 90% 세팅 → 패링 1회로 `Boss.State.Groggy` + 그로기 전환 확인 → `F` 인살 실행 → `F8`로 1초 만에 초기 위치/체력 100%/체간 0% 복귀 확인. (`F6`으로 즉시 100% 그로기 테스트도 가능)
5. **본 게임 격리 확인:** 기존 `Lvl_ThirdPerson` 레벨을 열어 플레이했을 때 `1~4`, `F1~F8` 디버그 키가 전혀 작동하지 않으면 완벽히 분리된 것입니다.
6. **UE5 내장 GAS 디버거:** 플레이 중 작은따옴표(**`'`**, 숫자 `1` 왼쪽이 아니라 엔터 왼쪽 키)를 누르고 넘패드 **`3`**을 눌러 GAS 어트리뷰트·태그·권한 상태를 실시간 확인합니다.
