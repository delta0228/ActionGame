#include "Debug/CombatGymGameMode.h"
#include "Debug/CombatGymPlayerController.h"
#include "Action/ActionHUD.h"
#include "GameFramework/Pawn.h"
#include "UObject/ConstructorHelpers.h"

ACombatGymGameMode::ACombatGymGameMode()
{
	HUDClass = AActionHUD::StaticClass();
	PlayerControllerClass = ACombatGymPlayerController::StaticClass();

	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBP(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	if (PlayerPawnBP.Succeeded())
	{
		DefaultPawnClass = PlayerPawnBP.Class;
	}
}
