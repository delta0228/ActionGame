#include "Debug/CombatGymPlayerController.h"
#include "Debug/CombatDebugComponent.h"
#include "GameFramework/PlayerInput.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "GameplayEffect.h"
#include "UObject/ConstructorHelpers.h"

ACombatGymPlayerController::ACombatGymPlayerController()
{
	CombatDebugComponent = CreateDefaultSubobject<UCombatDebugComponent>(TEXT("CombatDebugComponent"));

	// Ensure core player movement/combat IMC_Default is always loaded in Combat Gym
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> DefaultIMCFinder(TEXT("/Game/Input/IMC_Default.IMC_Default"));
	if (DefaultIMCFinder.Succeeded() && !DefaultMappingContexts.Contains(DefaultIMCFinder.Object))
	{
		DefaultMappingContexts.Add(DefaultIMCFinder.Object);
	}
}

void ACombatGymPlayerController::BeginPlay()
{
	// Auto-wire CombatGym Editor-generated IMC, 11 IA_Debug_*, and GE_Debug_* assets if not already overridden in Blueprint
	if (CombatDebugComponent)
	{
		if (!CombatDebugComponent->DebugMappingContext)
		{
			CombatDebugComponent->DebugMappingContext = LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/CombatGym/Input/IMC_CombatGymDebug.IMC_CombatGymDebug"));
		}

		auto LoadIA = [](TObjectPtr<UInputAction>& Slot, const TCHAR* Path)
		{
			if (!Slot)
			{
				Slot = LoadObject<UInputAction>(nullptr, Path);
			}
		};

		LoadIA(CombatDebugComponent->IA_Debug_Pattern1,   TEXT("/Game/CombatGym/Input/IA_Debug_Pattern1.IA_Debug_Pattern1"));
		LoadIA(CombatDebugComponent->IA_Debug_Pattern2,   TEXT("/Game/CombatGym/Input/IA_Debug_Pattern2.IA_Debug_Pattern2"));
		LoadIA(CombatDebugComponent->IA_Debug_Pattern3,   TEXT("/Game/CombatGym/Input/IA_Debug_Pattern3.IA_Debug_Pattern3"));
		LoadIA(CombatDebugComponent->IA_Debug_AutoLoop,   TEXT("/Game/CombatGym/Input/IA_Debug_AutoLoop.IA_Debug_AutoLoop"));
		LoadIA(CombatDebugComponent->IA_Debug_ToggleAI,   TEXT("/Game/CombatGym/Input/IA_Debug_ToggleAI.IA_Debug_ToggleAI"));
		LoadIA(CombatDebugComponent->IA_Debug_Slomo,      TEXT("/Game/CombatGym/Input/IA_Debug_Slomo.IA_Debug_Slomo"));
		LoadIA(CombatDebugComponent->IA_Debug_DrawHitbox, TEXT("/Game/CombatGym/Input/IA_Debug_DrawHitbox.IA_Debug_DrawHitbox"));
		LoadIA(CombatDebugComponent->IA_Debug_Posture90,  TEXT("/Game/CombatGym/Input/IA_Debug_Posture90.IA_Debug_Posture90"));
		LoadIA(CombatDebugComponent->IA_Debug_Posture100, TEXT("/Game/CombatGym/Input/IA_Debug_Posture100.IA_Debug_Posture100"));
		LoadIA(CombatDebugComponent->IA_Debug_GodMode,    TEXT("/Game/CombatGym/Input/IA_Debug_GodMode.IA_Debug_GodMode"));
		LoadIA(CombatDebugComponent->IA_Debug_ResetAll,   TEXT("/Game/CombatGym/Input/IA_Debug_ResetAll.IA_Debug_ResetAll"));

		if (!CombatDebugComponent->GE_Debug_SetPostureClass)
		{
			CombatDebugComponent->GE_Debug_SetPostureClass = LoadClass<UGameplayEffect>(nullptr, TEXT("/Game/CombatGym/GAS/GE_Debug_SetPosture.GE_Debug_SetPosture_C"));
		}
		if (!CombatDebugComponent->GE_Debug_FullResetClass)
		{
			CombatDebugComponent->GE_Debug_FullResetClass = LoadClass<UGameplayEffect>(nullptr, TEXT("/Game/CombatGym/GAS/GE_Debug_FullReset.GE_Debug_FullReset_C"));
		}
	}

	Super::BeginPlay();

	// Prevent UE5 Development build's built-in F1-F8 viewmode hotkeys (Wireframe/Unlit/Lit/ShaderComplexity)
	// from hijacking Combat Gym's F1-F8 debug controls!
	if (PlayerInput)
	{
		static const TSet<FKey> CombatGymFKeys = {
			EKeys::F1, EKeys::F2, EKeys::F3, EKeys::F4,
			EKeys::F5, EKeys::F6, EKeys::F7, EKeys::F8
		};
		PlayerInput->DebugExecBindings.RemoveAll([](const FKeyBind& Bind)
		{
			return CombatGymFKeys.Contains(Bind.Key);
		});
	}
}
