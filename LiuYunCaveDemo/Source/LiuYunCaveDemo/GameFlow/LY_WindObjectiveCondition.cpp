#include "GameFlow/LY_WindObjectiveCondition.h"
#include "Mechanics/LY_WindField.h"
#include "Player/LY_PlayerCharacter.h"

FString ULY_Condition_EnterWindField::Validate_Implementation() const
{
	if (!IsValid(WindField)) return TEXT("Missing WindField");
	return {};
}

bool ULY_Condition_EnterWindField::IsSatisfied_Implementation() const
{
	const auto* Player = Cast<ALY_PlayerCharacter>(GetPlayerPawn());
	return Player && IsValid(WindField) && Player->GetCurrentWindField() == WindField;
}

void ULY_Condition_EnterWindField::StartListening_Implementation()
{
	ListeningPlayer = Cast<ALY_PlayerCharacter>(GetPlayerPawn());
	if (auto* Player = ListeningPlayer.Get())
		Player->OnEnteredWindField.AddUniqueDynamic(this, &ULY_Condition_EnterWindField::HandleEnteredWindField);
}

void ULY_Condition_EnterWindField::StopListening_Implementation()
{
	if (auto* Player = ListeningPlayer.Get())
		Player->OnEnteredWindField.RemoveDynamic(this, &ULY_Condition_EnterWindField::HandleEnteredWindField);
	ListeningPlayer.Reset();
}

void ULY_Condition_EnterWindField::HandleEnteredWindField(ALY_WindField* Field)
{
	if (Field == WindField && IsSatisfied()) NotifySatisfied();
}
