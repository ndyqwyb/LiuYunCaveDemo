#include "Puzzle/LY_ToggleRingPuzzleManager.h"

#include "Mechanics/LY_FirePillar.h"
#include "Puzzle/LY_PuzzleRewardComponent.h"

ALY_ToggleRingPuzzleManager::ALY_ToggleRingPuzzleManager()
{
	RingPillars.SetNum(RingSize);
	PuzzleRewards = CreateDefaultSubobject<ULY_PuzzleRewardComponent>(TEXT("PuzzleRewards"));
	PuzzleRewards->RewardChests.SetNum(1);
}

void ALY_ToggleRingPuzzleManager::BeginPlay()
{
	Super::BeginPlay();

	TSet<ALY_FirePillar*> Seen;
	for (int32 Index = 0; Index < RingPillars.Num(); ++Index)
	{
		ALY_FirePillar* Pillar = RingPillars[Index];
		if (!IsValid(Pillar) || Seen.Contains(Pillar))
		{
			UE_LOG(LogTemp, Error, TEXT("%s: RingPillars[%d] is missing or duplicated."), *GetName(), Index);
			return;
		}
		Seen.Add(Pillar);
	}
	if (RingPillars.Num() != RingSize)
	{
		UE_LOG(LogTemp, Error, TEXT("%s: RingPillars requires exactly six pillars."), *GetName());
		return;
	}

	// 等各方碑的 BeginPlay 完成后统一设置亮灭，期间禁止单独点亮。
	for (ALY_FirePillar* Pillar : RingPillars)
	{
		Pillar->SetInputMode(ELY_PillarInputMode::Locked);
	}
	InitializeTimer = GetWorldTimerManager().SetTimerForNextTick(
		this, &ALY_ToggleRingPuzzleManager::InitializeRing);
}

void ALY_ToggleRingPuzzleManager::InitializeRing()
{
	for (int32 Index = 0; Index < RingSize; ++Index)
	{
		ALY_FirePillar* Pillar = RingPillars[Index];
		if (!IsValid(Pillar))
		{
			return;
		}
		Pillar->OnPillarPressed.AddUObject(this, &ALY_ToggleRingPuzzleManager::OnPillarPressed);
		Pillar->SetSealed(false);
		Pillar->SetLit(Index % 2 == 0);
	}
	RefreshInput();
}

void ALY_ToggleRingPuzzleManager::RefreshInput()
{
	for (ALY_FirePillar* Pillar : RingPillars)
	{
		Pillar->SetInputMode(Pillar->IsLit() ? ELY_PillarInputMode::Locked : ELY_PillarInputMode::ReportPress);
	}
}

void ALY_ToggleRingPuzzleManager::OnPillarPressed(ALY_FirePillar* Pillar)
{
	if (IsPuzzleSolved() || !IsValid(Pillar) || Pillar->IsLit())
	{
		return;
	}
	const int32 Index = RingPillars.IndexOfByKey(Pillar);
	if (Index == INDEX_NONE || RingPillars.ContainsByPredicate([](const ALY_FirePillar* Item) { return !IsValid(Item); }))
	{
		return;
	}

	Pillar->SetLit(true);
	RingPillars[(Index + RingSize - 1) % RingSize]->ToggleLit();
	RingPillars[(Index + 1) % RingSize]->ToggleLit();

	const bool bAllLit = !RingPillars.ContainsByPredicate([](const ALY_FirePillar* Item) { return !Item->IsLit(); });
	RefreshInput();
	OnPillarToggled.Broadcast(Index + 1);
	if (bAllLit) MarkPuzzleSolved();
}

void ALY_ToggleRingPuzzleManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(InitializeTimer);
	for (ALY_FirePillar* Pillar : RingPillars)
	{
		if (IsValid(Pillar))
		{
			Pillar->OnPillarPressed.RemoveAll(this);
		}
	}
	Super::EndPlay(EndPlayReason);
}
