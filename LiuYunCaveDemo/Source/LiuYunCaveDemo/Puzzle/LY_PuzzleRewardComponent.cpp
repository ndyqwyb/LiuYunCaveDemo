#include "Puzzle/LY_PuzzleRewardComponent.h"
#include "Puzzle/LY_Puzzle.h"
#include "GameFlow/LY_RespawnComponent.h"

#include "Camera/CameraActor.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Mechanics/LY_BridgeConsole.h"
#include "Mechanics/LY_Chest.h"
#include "Mechanics/LY_FirePillar.h"
#include "Puzzle/LY_SequencePuzzleManager.h"
#include "Puzzle/LY_ToggleRingPuzzleManager.h"
#include "Puzzle/LY_TutorialPuzzleManager.h"

bool ULY_PuzzleRewardComponent::IsTutorialReward() const
{
	return Cast<ALY_TutorialPuzzleManager>(GetOwner()) != nullptr;
}

bool ULY_PuzzleRewardComponent::IsRingReward() const
{
	return Cast<ALY_ToggleRingPuzzleManager>(GetOwner()) != nullptr;
}

void ULY_PuzzleRewardComponent::BeginPlay()
{
	Super::BeginPlay();
	if (auto* Respawn = ULY_RespawnComponent::Find(this))
		Respawn->OnRespawnStarted.AddUObject(this, &ULY_PuzzleRewardComponent::InterruptShot);

	if (auto* Sequence = Cast<ALY_SequencePuzzleManager>(GetOwner()))
	{
		Sequence->OnRoundComplete.AddUniqueDynamic(this, &ULY_PuzzleRewardComponent::UnlockRound);
	}
	else if (auto* Puzzle = Cast<ALY_Puzzle>(GetOwner()))
	{
		if (auto* Tutorial = Cast<ALY_TutorialPuzzleManager>(Puzzle))
		{
			if (!IsValid(RewardConsole))
			{
				UE_LOG(LogTemp, Warning, TEXT("%s: PuzzleRewards.RewardConsole is missing."), *GetNameSafe(Tutorial));
				return;
			}
			if (!IsValid(Tutorial->TutorialPillar)) return;
		}
		Puzzle->OnPuzzleSolved.AddUniqueDynamic(this, &ULY_PuzzleRewardComponent::OnPuzzleSolved);
		if (IsValid(RewardConsole)) RewardConsole->InitializeRewardLock(!Puzzle->IsPuzzleSolved());
		if (Puzzle->IsPuzzleSolved())
		{
			bRewardStarted = true;
			if (IsRingReward()) UnlockRound(1);
		}
	}
}

void ULY_PuzzleRewardComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (auto* Respawn = ULY_RespawnComponent::Find(this)) Respawn->OnRespawnStarted.RemoveAll(this);
	if (auto* Sequence = Cast<ALY_SequencePuzzleManager>(GetOwner()))
	{
		Sequence->OnRoundComplete.RemoveDynamic(this, &ULY_PuzzleRewardComponent::UnlockRound);
	}
	else if (auto* Puzzle = Cast<ALY_Puzzle>(GetOwner()))
	{
		Puzzle->OnPuzzleSolved.RemoveDynamic(this, &ULY_PuzzleRewardComponent::OnPuzzleSolved);
	}
	GetWorld()->GetTimerManager().ClearTimer(ShotTimer);
	FinishShot();
	Super::EndPlay(EndPlayReason);
}

void ULY_PuzzleRewardComponent::UnlockRound(int32 Round)
{
	if (Round < 1 || !RewardChests.IsValidIndex(Round - 1) || !IsValid(RewardChests[Round - 1]))
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: No reward chest assigned for round %d."), *GetNameSafe(GetOwner()), Round);
		return;
	}
	RewardChests[Round - 1]->Unlock();
}

void ULY_PuzzleRewardComponent::OnPuzzleSolved()
{
	if (bRewardStarted) return;
	bRewardStarted = true;

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	// 无镜头或玩家正处于其他过场时，仍然发放奖励，不抢镜头和输入。
	if (!IsValid(RewardCamera) || !IsValid(Pawn) || !Pawn->InputEnabled() || PC->GetViewTarget() != Pawn)
	{
		RevealRewards();
		return;
	}

	ShotController = PC;
	LockedPawn = Pawn;
	Pawn->DisableInput(PC);
	PC->SetIgnoreMoveInput(true);
	PC->SetIgnoreLookInput(true);
	PC->SetViewTargetWithBlend(RewardCamera, RewardBlendTime, VTBlend_EaseInOut, 2.f);
	if (RewardBlendTime > 0.f)
	{
		GetWorld()->GetTimerManager().SetTimer(ShotTimer, this, &ULY_PuzzleRewardComponent::RevealRewards, RewardBlendTime);
	}
	else
	{
		RevealRewards();
	}
}

void ULY_PuzzleRewardComponent::RevealRewards()
{
	if (bRevealed) return;
	bRevealed = true;
	if (IsRingReward())
	{
		UnlockRound(1);
	}
	if (IsValid(RewardConsole))
	{
		RewardConsole->Unlock();
	}

	if (!ShotController.IsValid()) return;
	if (IsValid(RewardCamera) && RewardHoldTime > 0.f)
	{
		GetWorld()->GetTimerManager().SetTimer(ShotTimer, this, &ULY_PuzzleRewardComponent::ReturnToPlayer, RewardHoldTime);
	}
	else
	{
		ReturnToPlayer();
	}
}

void ULY_PuzzleRewardComponent::ReturnToPlayer()
{
	APlayerController* PC = ShotController.Get();
	if (PC && PC->GetPawn() && RewardBlendTime > 0.f)
	{
		PC->SetViewTargetWithBlend(PC->GetPawn(), RewardBlendTime, VTBlend_EaseInOut, 2.f);
		GetWorld()->GetTimerManager().SetTimer(ShotTimer, this, &ULY_PuzzleRewardComponent::FinishShot, RewardBlendTime);
	}
	else
	{
		FinishShot();
	}
}

void ULY_PuzzleRewardComponent::FinishShot()
{
	if (APlayerController* PC = ShotController.Get())
	{
		if (PC->GetPawn())
		{
			PC->SetViewTarget(PC->GetPawn());
		}
		if (APawn* Pawn = LockedPawn.Get())
		{
			Pawn->EnableInput(PC);
		}
		PC->SetIgnoreMoveInput(false);
		PC->SetIgnoreLookInput(false);
	}
	LockedPawn.Reset();
	ShotController.Reset();
}

void ULY_PuzzleRewardComponent::InterruptShot()
{
	if (!ShotController.IsValid()) return;
	GetWorld()->GetTimerManager().ClearTimer(ShotTimer);
	FinishShot();
	// 切镜被打断时仍需兑现已经完成的谜题奖励。
	RevealRewards();
}
