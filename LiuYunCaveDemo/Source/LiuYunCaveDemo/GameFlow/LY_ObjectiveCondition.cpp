#include "GameFlow/LY_ObjectiveCondition.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

UWorld* ULY_ObjectiveCondition::GetWorld() const
{
	return !IsTemplate() && GetOuter() ? GetOuter()->GetWorld() : nullptr;
}

APawn* ULY_ObjectiveCondition::GetPlayerPawn() const
{
	const UWorld* World = GetWorld();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	return PC ? PC->GetPawn() : nullptr;
}

void ULY_ObjectiveCondition::NotifySatisfied()
{
	OnSatisfied.ExecuteIfBound();
}
