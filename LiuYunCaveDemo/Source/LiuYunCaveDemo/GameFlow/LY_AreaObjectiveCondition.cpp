#include "GameFlow/LY_AreaObjectiveCondition.h"
#include "GameFlow/LY_ObjectiveTrigger.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"

FString ULY_Condition_ReachArea::Validate_Implementation() const
{
	if (!IsValid(Trigger)) return TEXT("Missing Trigger");
	if (!IsValid(Trigger->Box) || Trigger->Box->GetScaledBoxExtent().GetMin() <= 0.)
		return TEXT("Trigger requires a non-empty Box");
	return {};
}

bool ULY_Condition_ReachArea::IsSatisfied_Implementation() const
{
	return IsValid(Trigger) && Trigger->ContainsPlayer(GetPlayerPawn());
}

void ULY_Condition_ReachArea::StartListening_Implementation()
{
	if (!IsValid(Trigger)) return;
	ListeningTrigger = Trigger;
	Trigger->Box->OnComponentBeginOverlap.AddUniqueDynamic(this, &ULY_Condition_ReachArea::HandleEnter);
	Trigger->SetListening(true);
}

void ULY_Condition_ReachArea::StopListening_Implementation()
{
	if (auto* Area = ListeningTrigger.Get())
	{
		Area->Box->OnComponentBeginOverlap.RemoveDynamic(this, &ULY_Condition_ReachArea::HandleEnter);
		Area->SetListening(false);
	}
	ListeningTrigger.Reset();
}

void ULY_Condition_ReachArea::HandleEnter(UPrimitiveComponent* Component, AActor* Other,
	UPrimitiveComponent* OtherComp, int32, bool, const FHitResult&)
{
	const ACharacter* Player = Cast<ACharacter>(GetPlayerPawn());
	if (ListeningTrigger.IsValid() && Component == ListeningTrigger->Box &&
		IsValid(Player) && Other == Player && OtherComp == Player->GetCapsuleComponent())
		NotifySatisfied();
}
