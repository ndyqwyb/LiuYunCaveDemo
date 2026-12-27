#include "GameFlow/LY_ChestComponent.h"
#include "Algo/Find.h"
#include "Mechanics/LY_Chest.h"

ULY_ChestComponent::ULY_ChestComponent()
{
	Feature = ELY_FlowFeature::Chests;
}

FString ULY_ChestComponent::ValidateConfiguration() const
{
	if (RegisteredChests.IsEmpty()) return TEXT("RegisteredChests is empty");
	TSet<int32> IDs;
	TSet<const ALY_Chest*> Actors;
	for (int32 Index = 0; Index < RegisteredChests.Num(); ++Index)
	{
		const auto& Entry = RegisteredChests[Index];
		if (Entry.ChestID <= 0) return FString::Printf(TEXT("Invalid Chest ID at index %d"), Index);
		if (IDs.Contains(Entry.ChestID)) return FString::Printf(TEXT("Duplicate Chest ID %d"), Entry.ChestID);
		if (!IsValid(Entry.ChestActor)) return FString::Printf(TEXT("Missing chest actor for ID %d"), Entry.ChestID);
		if (Actors.Contains(Entry.ChestActor)) return FString::Printf(TEXT("Duplicate chest actor %s"), *Entry.ChestActor->GetName());
		IDs.Add(Entry.ChestID);
		Actors.Add(Entry.ChestActor);
	}
	return {};
}

void ULY_ChestComponent::InitializeFlow()
{
	for (const auto& Entry : RegisteredChests)
	{
		Registry.Add(Entry.ChestID, Entry);
		Entry.ChestActor->OnChestUnlocked.AddUniqueDynamic(this, &ULY_ChestComponent::HandleChestChanged);
		Entry.ChestActor->OnChestOpened.AddUniqueDynamic(this, &ULY_ChestComponent::HandleChestChanged);
	}
}

void ULY_ChestComponent::SyncInitialState()
{
	// 包括宝箱 BeginPlay 直接恢复的状态，以及绑定后、同步前发生的开箱。
	for (const auto& Pair : Registry)
	{
		const ALY_Chest* Chest = Pair.Value.ChestActor;
		if (IsValid(Chest) && Chest->IsOpened()) OpenedIDs.Add(Pair.Key);
	}
	bSynced = true;
}

void ULY_ChestComponent::StartFlow()
{
	OnChestProgressChanged.Broadcast(GetOpenedChestCount(), GetTotalChestCount());
}

void ULY_ChestComponent::HandleChestChanged(ALY_Chest* Chest)
{
	if (!bSynced || !IsValid(Chest)) return;
	const auto* Entry = Algo::FindByPredicate(Registry, [Chest](const auto& Pair) { return Pair.Value.ChestActor == Chest; });
	if (!Entry || IsChestOpened(Entry->Key)) return;

	const bool bOpened = Chest->IsOpened();
	if (bOpened) OpenedIDs.Add(Entry->Key);
	OnChestStateChanged.Broadcast(Entry->Key, Chest, Chest->GetMechanicState());
	if (bOpened && bSynced) OnChestProgressChanged.Broadcast(GetOpenedChestCount(), GetTotalChestCount());
	RefreshFlowDebug();
}

ALY_Chest* ULY_ChestComponent::GetChestByID(int32 ChestID) const
{
	const auto* Entry = Registry.Find(ChestID);
	return Entry && IsValid(Entry->ChestActor) ? Entry->ChestActor.Get() : nullptr;
}

bool ULY_ChestComponent::IsChestUnlocked(int32 ChestID) const
{
	const auto* Chest = GetChestByID(ChestID);
	return Chest && Chest->IsUnlocked();
}

TArray<int32> ULY_ChestComponent::GetOpenedChestIDs() const
{
	TArray<int32> Result = OpenedIDs.Array();
	Result.Sort();
	return Result;
}

int32 ULY_ChestComponent::GetRequiredChestCount() const
{
	int32 Count = 0;
	for (const auto& Pair : Registry)
	{
		if (Pair.Value.bRequiredForCompletion) ++Count;
	}
	return Count;
}

int32 ULY_ChestComponent::GetOpenedRequiredChestCount() const
{
	int32 Count = 0;
	for (int32 ID : OpenedIDs)
	{
		if (Registry.FindChecked(ID).bRequiredForCompletion) ++Count;
	}
	return Count;
}

bool ULY_ChestComponent::AreAllRequiredChestsOpened() const
{
	return bSynced && GetOpenedRequiredChestCount() == GetRequiredChestCount();
}

FString ULY_ChestComponent::GetDebugSummary() const
{
	if (!bSynced) return TEXT("Waiting for initial state");
	TArray<int32> Available, Locked;
	for (const auto& Pair : Registry)
	{
		if (!IsChestOpened(Pair.Key)) (IsChestUnlocked(Pair.Key) ? Available : Locked).Add(Pair.Key);
	}
	auto List = [](TArray<int32> IDs)
	{
		IDs.Sort();
		return IDs.IsEmpty() ? FString(TEXT("-")) :
			FString::JoinBy(IDs, TEXT(", "), [](int32 ID) { return FString::FromInt(ID); });
	};
	return FString::Printf(TEXT("%d/%d  |  Required %d/%d\n  Opened %s  |  Available %s  |  Locked %s"),
		GetOpenedChestCount(), GetTotalChestCount(), GetOpenedRequiredChestCount(), GetRequiredChestCount(),
		*List(OpenedIDs.Array()), *List(MoveTemp(Available)), *List(MoveTemp(Locked)));
}

void ULY_ChestComponent::ShutdownFlow()
{
	bSynced = false;
	for (const auto& Pair : Registry)
	{
		ALY_Chest* Chest = Pair.Value.ChestActor;
		if (!IsValid(Chest)) continue;
		Chest->OnChestUnlocked.RemoveDynamic(this, &ULY_ChestComponent::HandleChestChanged);
		Chest->OnChestOpened.RemoveDynamic(this, &ULY_ChestComponent::HandleChestChanged);
	}
	OpenedIDs.Reset();
	Registry.Reset();
}
