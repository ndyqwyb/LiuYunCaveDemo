#include "GameFlow/LY_GameFlowComponent.h"
#include "GameFlow/LY_GameFlowManager.h"

ULY_GameFlowComponent::ULY_GameFlowComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

ALY_GameFlowManager* ULY_GameFlowComponent::GetFlowManager() const
{
	return Cast<ALY_GameFlowManager>(GetOwner());
}

void ULY_GameFlowComponent::SetWaitingForSource(bool bWaiting)
{
	if (bWaitingForSource == bWaiting) return;
	bWaitingForSource = bWaiting;
	if (auto* Flow = GetFlowManager())
	{
		if (!bWaiting) Flow->TryStartFlow();
		Flow->RefreshDebug();
	}
}

void ULY_GameFlowComponent::RefreshFlowDebug() const
{
	if (auto* Flow = GetFlowManager()) Flow->RefreshDebug();
}
