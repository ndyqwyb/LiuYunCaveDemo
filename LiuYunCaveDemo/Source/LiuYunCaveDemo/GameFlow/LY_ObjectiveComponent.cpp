#include "GameFlow/LY_ObjectiveComponent.h"
#include "GameFlow/LY_GameFlowManager.h"
#include "GameFlow/LY_ObjectiveCondition.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

ULY_ObjectiveComponent::ULY_ObjectiveComponent()
{
	Feature = ELY_FlowFeature::Objectives;
}

FString ULY_ObjectiveComponent::ValidateConfiguration() const
{
	if (Objectives.IsEmpty()) return TEXT("Objectives is empty");
	TSet<FName> IDs;
	for (int32 Index = 0; Index < Objectives.Num(); ++Index)
	{
		const auto& Step = Objectives[Index];
		const FString ID = Step.ObjectiveID.ToString();
		if (Step.ObjectiveID.IsNone()) return FString::Printf(TEXT("Missing Objective ID at index %d"), Index);
		if (IDs.Contains(Step.ObjectiveID)) return TEXT("Duplicate Objective ID ") + ID;
		IDs.Add(Step.ObjectiveID);
		if (!IsValid(Step.Condition)) return ID + TEXT(" missing Condition");
		const FString Error = Step.Condition->Validate();
		if (!Error.IsEmpty()) return ID + TEXT(" - ") + Error;
		if (GetFlowManager()->bEnableRespawn && !IsValid(Step.RespawnPoint)) return ID + TEXT(" missing RespawnPoint");
	}
	return {};
}

void ULY_ObjectiveComponent::InitializeFlow()
{
	// 固定这次游戏中的排列顺序。初始条件检查等所有机关同步后再做。
	Steps = Objectives;
#if WITH_EDITOR
	if (GetWorld()->WorldType == EWorldType::PIE)
	{
		const int32 Start = GetFlowManager()->PIEStartObjective;
		if (Start < 1 || Start > Steps.Num())
		{
			UE_LOG(LogTemp, Warning, TEXT("PIE Start Objective %d outside 1..%d. Starting at 1."), Start, Steps.Num());
			return;
		}
		// 仅预填本次 PIE 的任务记录。跳过的任务不绑定条件、不广播完成事件。
		for (int32 Index = 0; Index < Start - 1; ++Index)
			CompletedIDs.Add(Steps[Index].ObjectiveID);
	}
#endif
}

void ULY_ObjectiveComponent::StartFlow()
{
	Controller = GetWorld()->GetFirstPlayerController();
	if (Controller.IsValid())
		Controller->GetOnNewPawnNotifier().AddUObject(this, &ULY_ObjectiveComponent::HandlePawnChanged);
	Advance();
}

void ULY_ObjectiveComponent::HandleSatisfied()
{
	if (!Steps.IsValidIndex(ActiveIndex)) return;
	bSatisfied = true;
	Advance();
}

void ULY_ObjectiveComponent::StopCurrentCondition()
{
	if (!Steps.IsValidIndex(ActiveIndex)) return;
	ULY_ObjectiveCondition* Condition = Steps[ActiveIndex].Condition;
	if (IsValid(Condition) && Condition->OnSatisfied.IsBound())
	{
		Condition->OnSatisfied.Unbind();
		Condition->StopListening();
	}
}

void ULY_ObjectiveComponent::HandlePawnChanged(APawn* NewPawn)
{
	if (!Steps.IsValidIndex(ActiveIndex)) return;
	// 重生换 Pawn 后重新绑定当前条件，不重播任务激活事件。
	StopCurrentCondition();
	if (Steps.IsValidIndex(ActiveIndex)) ListenToCurrent();
}

void ULY_ObjectiveComponent::ListenToCurrent()
{
	ULY_ObjectiveCondition* Condition = Steps[ActiveIndex].Condition;
	if (Condition->IsSatisfied())
	{
		HandleSatisfied();
		return;
	}
	if (!Steps.IsValidIndex(ActiveIndex)) return;
	Condition->OnSatisfied.BindUObject(this, &ULY_ObjectiveComponent::HandleSatisfied);
	Condition->StartListening();
}

void ULY_ObjectiveComponent::Advance()
{
	// 开启碰撞或广播蓝图事件时可能同步完成。由外层循环统一推进，避免递归、重复激活。
	if (bAdvancing || Steps.IsEmpty() || AreAllObjectivesCompleted()) return;
	TGuardValue<bool> Guard(bAdvancing, true);
	while (!Steps.IsEmpty())
	{
		if (ActiveIndex == INDEX_NONE)
		{
			ActiveIndex = CompletedIDs.Num();
			ListenToCurrent();
			if (Steps.IsEmpty()) return;
			if (!bSatisfied) OnObjectiveActivated.Broadcast(GetCurrentObjectiveID());
		}
		if (!bSatisfied || Steps.IsEmpty()) break;

		const FName FinishedID = GetCurrentObjectiveID();
		StopCurrentCondition();
		if (Steps.IsEmpty()) return;
		CompletedIDs.Add(FinishedID);
		ActiveIndex = INDEX_NONE;
		bSatisfied = false;
		OnObjectiveCompleted.Broadcast(FinishedID);
		if (AreAllObjectivesCompleted())
		{
			OnAllObjectivesCompleted.Broadcast();
			break;
		}
	}
	RefreshFlowDebug();
}

FName ULY_ObjectiveComponent::GetCurrentObjectiveID() const
{
	return Steps.IsValidIndex(ActiveIndex) ? Steps[ActiveIndex].ObjectiveID : NAME_None;
}

bool ULY_ObjectiveComponent::GetCurrentObjective(FLY_Objective& Objective) const
{
	const bool bActive = Steps.IsValidIndex(ActiveIndex);
	Objective = bActive ? Steps[ActiveIndex] : FLY_Objective{};
	return bActive;
}

FString ULY_ObjectiveComponent::GetDebugSummary() const
{
	const FString Progress = FString::Printf(TEXT("%d/%d"), CompletedIDs.Num(), Steps.Num());
	if (AreAllObjectivesCompleted()) return Progress + TEXT("  |  Complete");
	if (!Steps.IsValidIndex(ActiveIndex)) return Progress + TEXT("  |  Waiting");
	const auto& Step = Steps[ActiveIndex];
	return FString::Printf(TEXT("%s  |  %s  %s"), *Progress, *Step.ObjectiveID.ToString(), *Step.ObjectiveName.ToString());
}

void ULY_ObjectiveComponent::ShutdownFlow()
{
	if (Controller.IsValid()) Controller->GetOnNewPawnNotifier().RemoveAll(this);
	Controller.Reset();
	StopCurrentCondition();
	Steps.Reset();
	CompletedIDs.Reset();
	ActiveIndex = INDEX_NONE;
	bSatisfied = false;
}
