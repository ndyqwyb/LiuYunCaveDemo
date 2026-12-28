#include "Puzzle/LY_SequencePuzzleManager.h"
#include "GameFlow/LY_RespawnComponent.h"

#include "Mechanics/LY_FirePillar.h"
#include "Puzzle/LY_PuzzleConfigDataAsset.h"
#include "Puzzle/LY_PuzzleRewardComponent.h"
#include "Camera/CameraActor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

ALY_SequencePuzzleManager::ALY_SequencePuzzleManager()
{
	PuzzleRewards = CreateDefaultSubobject<ULY_PuzzleRewardComponent>(TEXT("PuzzleRewards"));
	PuzzleRewards->RewardChests.SetNum(3);
}

void ALY_SequencePuzzleManager::BeginPlay()
{
	Super::BeginPlay();
	if (auto* Respawn = ULY_RespawnComponent::Find(this))
		Respawn->OnRespawnStarted.AddUObject(this, &ALY_SequencePuzzleManager::InterruptRound);
	// 等各方碑完成 BeginPlay，避免开局参数覆盖封印状态。
	PlaybackTimer = GetWorldTimerManager().SetTimerForNextTick(
		this, &ALY_SequencePuzzleManager::InitializePillars);
}

bool ALY_SequencePuzzleManager::HasValidSetup() const
{
	if (!IsValid(ShotCamera) || !IsValid(PuzzleConfig) || Pillars.Num() != 5 ||
		PuzzleConfig->RoundLengths.Num() != 3 || PuzzleConfig->RoundTimeLimits.Num() != 3 ||
		PuzzleConfig->FlashDuration <= 0.f || PuzzleConfig->GapDuration < 0.f)
	{
		return false;
	}

	TSet<int32> Indices;
	for (const ALY_FirePillar* Pillar : Pillars)
	{
		if (!IsValid(Pillar) || Pillar->MechIndex < 1 || Pillar->MechIndex > Pillars.Num() ||
			Indices.Contains(Pillar->MechIndex))
		{
			return false;
		}
		Indices.Add(Pillar->MechIndex);
	}

	for (int32 Round = 0; Round < PuzzleConfig->RoundLengths.Num(); ++Round)
	{
		const int32 Length = PuzzleConfig->RoundLengths[Round];
		if (Length < 1 || Length > Pillars.Num() || PuzzleConfig->RoundTimeLimits[Round] <= 0.f)
		{
			return false;
		}
	}
	return true;
}

void ALY_SequencePuzzleManager::InitializePillars()
{
	if (!HasValidSetup())
	{
		UE_LOG(LogTemp, Error, TEXT("%s: Check ShotCamera, PuzzleConfig (3 rounds, positive durations) and 5 unique pillars numbered 1-5."), *GetName());
		return;
	}

	for (ALY_FirePillar* Pillar : Pillars)
	{
		Pillar->OnPillarPressed.AddUObject(this, &ALY_SequencePuzzleManager::OnPillarPressed);
	}
	SetPillarsSealed(true);
	bReady = true;
	OnRoundSealed.Broadcast();
}

void ALY_SequencePuzzleManager::SetPillarsSealed(bool bSealed)
{
	for (ALY_FirePillar* Pillar : Pillars)
	{
		if (IsValid(Pillar))
		{
			Pillar->SetInputMode(ELY_PillarInputMode::Locked);
			Pillar->SetLit(false);
			Pillar->SetSealed(bSealed);
		}
	}
}

void ALY_SequencePuzzleManager::SetState(ELY_PuzzleState NewState)
{
	PuzzleState = NewState;
	OnPuzzleStateChanged.Broadcast(NewState);
}

bool ALY_SequencePuzzleManager::CanStartRound() const
{
	return bReady && IsValid(ShotCamera) && PuzzleState == ELY_PuzzleState::Sealed &&
		IsValid(PuzzleConfig) && PuzzleConfig->RoundLengths.IsValidIndex(CompletedRounds);
}

bool ALY_SequencePuzzleManager::StartPuzzle()
{
	if (!CanStartRound() || !HasValidSetup())
	{
		return false;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!IsValid(Pawn) || !Pawn->InputEnabled())
	{
		return false;
	}

	// 从五根方碑中无放回抽取。关闭随机时按关卡数组顺序演示。
	Sequence.Reset();
	for (int32 Index = 0; Index < Pillars.Num(); ++Index)
	{
		Sequence.Add(Index);
	}
	const int32 Length = PuzzleConfig->RoundLengths[CompletedRounds];
	if (PuzzleConfig->bAllowRandom)
	{
		for (int32 Index = 0; Index < Length; ++Index)
		{
			Sequence.Swap(Index, FMath::RandRange(Index, Sequence.Num() - 1));
		}
	}
	Sequence.SetNum(Length);
	Cursor = 0;

	ShotController = PC;
	LockedPawn = Pawn;
	PreviousView = PC->GetViewTarget();
	Pawn->DisableInput(PC);
	PC->SetIgnoreMoveInput(true);
	PC->SetIgnoreLookInput(true);
	constexpr float BlendIn = 0.8f;
	PC->SetViewTargetWithBlend(ShotCamera.Get(), BlendIn, VTBlend_EaseInOut, 2.f);
	SetState(ELY_PuzzleState::ReleasingSeal);
	SetPillarsSealed(false);
	// 从按下开关开始计时，切镜与解封并行，不另加等待时间。
	const float StartDelay = FMath::Max3(PuzzleConfig->DemonstrationStartDelay, BlendIn, SealReleaseDuration);
	GetWorldTimerManager().SetTimer(PlaybackTimer, this, &ALY_SequencePuzzleManager::BeginDemonstration,
		StartDelay, false);
	return true;
}

void ALY_SequencePuzzleManager::BeginDemonstration()
{
	SetState(ELY_PuzzleState::ShowingSequence);
	OnSequenceStarted.Broadcast();
	ShowNextPillar();
}

void ALY_SequencePuzzleManager::ShowNextPillar()
{
	ALY_FirePillar* Pillar = Pillars[Sequence[Cursor]];
	if (!IsValid(Pillar) || !ShotCamera || !LockedPawn.IsValid())
	{
		FinishRound(false);
		return;
	}
	Pillar->SetLit(true);
	OnPillarFlashing.Broadcast(Pillar->MechIndex);
	GetWorldTimerManager().SetTimer(PlaybackTimer, this, &ALY_SequencePuzzleManager::EndFlash,
		PuzzleConfig->FlashDuration, false);
}

void ALY_SequencePuzzleManager::EndFlash()
{
	ALY_FirePillar* Pillar = Pillars[Sequence[Cursor]];
	if (!IsValid(Pillar))
	{
		FinishRound(false);
		return;
	}
	Pillar->SetLit(false);
	++Cursor;
	if (Cursor == Sequence.Num())
	{
		ReturnCamera();
	}
	else if (PuzzleConfig->GapDuration > 0.f)
	{
		GetWorldTimerManager().SetTimer(PlaybackTimer, this, &ALY_SequencePuzzleManager::ShowNextPillar,
			PuzzleConfig->GapDuration, false);
	}
	else
	{
		ShowNextPillar();
	}
}

void ALY_SequencePuzzleManager::ReturnCamera()
{
	APlayerController* PC = ShotController.Get();
	if (!PC || !LockedPawn.IsValid())
	{
		FinishRound(false);
		return;
	}
	SetState(ELY_PuzzleState::ReturningCamera);
	constexpr float BlendOut = 1.f;
	PC->SetViewTargetWithBlend(PreviousView.IsValid() ? PreviousView.Get() : LockedPawn.Get(),
		BlendOut, VTBlend_EaseInOut, 2.f);
	GetWorldTimerManager().SetTimer(PlaybackTimer, this, &ALY_SequencePuzzleManager::AcceptInput, BlendOut, false);
}

void ALY_SequencePuzzleManager::RestorePlayer()
{
	if (APlayerController* PC = ShotController.Get())
	{
		if (AActor* View = PreviousView.IsValid() ? PreviousView.Get() : PC->GetPawn())
		{
			PC->SetViewTarget(View);
		}
		if (LockedPawn.IsValid() && LockedPawn.Get() == PC->GetPawn())
		{
			LockedPawn->EnableInput(PC);
		}
		PC->SetIgnoreMoveInput(false);
		PC->SetIgnoreLookInput(false);
	}
	ShotController.Reset();
	LockedPawn.Reset();
	PreviousView.Reset();
}

void ALY_SequencePuzzleManager::AcceptInput()
{
	if (!ShotController.IsValid() || !LockedPawn.IsValid() || ShotController->GetPawn() != LockedPawn.Get())
	{
		FinishRound(false);
		return;
	}
	RestorePlayer();
	Cursor = 0;
	for (ALY_FirePillar* Pillar : Pillars)
	{
		if (!IsValid(Pillar))
		{
			FinishRound(false);
			return;
		}
		Pillar->SetInputMode(ELY_PillarInputMode::ReportPress);
	}
	const float Limit = PuzzleConfig->RoundTimeLimits[CompletedRounds];
	FTimerManager& Timers = GetWorldTimerManager();
	Timers.SetTimer(ExpiryTimer, this, &ALY_SequencePuzzleManager::OnCountdownExpired, Limit, false);
	Timers.SetTimer(DisplayTimer, this, &ALY_SequencePuzzleManager::UpdateCountdown, 0.1f, true);
	SetState(ELY_PuzzleState::Countdown);
	SetState(ELY_PuzzleState::WaitingInput);
	OnChallengeStarted.Broadcast(CompletedRounds + 1, PuzzleConfig->RoundLengths.Num(), Sequence.Num(), Limit);
	OnProgressChanged.Broadcast(Sequence.Num(), Sequence.Num());
	OnCountdownTick.Broadcast(Limit);
}

void ALY_SequencePuzzleManager::OnPillarPressed(ALY_FirePillar* Pillar)
{
	if (PuzzleState != ELY_PuzzleState::WaitingInput)
	{
		return;
	}
	SetState(ELY_PuzzleState::Evaluating);
	if (GetRemainingTime() <= 0.f)
	{
		OnCountdownExpired();
		return;
	}

	if (Pillars[Sequence[Cursor]] != Pillar)
	{
		// 点错后冻结计时和输入，保留已有亮灯，错点的方碑也短暂点亮。
		ClearTimers();
		LockPillarInput();
		Pillar->SetLit(true);
		constexpr float WrongPressHold = 0.5f;
		GetWorldTimerManager().SetTimer(PlaybackTimer,
			FTimerDelegate::CreateUObject(this, &ALY_SequencePuzzleManager::FinishRound, false),
			WrongPressHold, false);
		return;
	}

	Pillar->SetLit(true);
	++Cursor;
	OnProgressChanged.Broadcast(Sequence.Num() - Cursor, Sequence.Num());
	if (Cursor == Sequence.Num())
	{
		FinishRound(true);
	}
	else
	{
		SetState(ELY_PuzzleState::WaitingInput);
	}
}

void ALY_SequencePuzzleManager::LockPillarInput()
{
	for (ALY_FirePillar* Pillar : Pillars)
	{
		if (IsValid(Pillar))
		{
			Pillar->SetInputMode(ELY_PillarInputMode::Locked);
		}
	}
}

float ALY_SequencePuzzleManager::GetRemainingTime() const
{
	return FMath::Max(0.f, GetWorldTimerManager().GetTimerRemaining(ExpiryTimer));
}

void ALY_SequencePuzzleManager::UpdateCountdown()
{
	OnCountdownTick.Broadcast(GetRemainingTime());
}

void ALY_SequencePuzzleManager::OnCountdownExpired()
{
	OnCountdownTick.Broadcast(0.f);
	FinishRound(false);
}

void ALY_SequencePuzzleManager::FinishRound(bool bSuccess)
{
	ClearTimers();
	RestorePlayer();
	Sequence.Reset();
	Cursor = 0;
	if (bSuccess)
	{
		++CompletedRounds;
	}
	const bool bDone = CompletedRounds == PuzzleConfig->RoundLengths.Num();
	if (!bSuccess)
	{
		SetPillarsSealed(true);
	}
	else
	{
		// 成功后立即锁定交互，保留最后一次点亮的反馈。
		LockPillarInput();
	}

	if (bSuccess)
	{
		SetState(ELY_PuzzleState::RoundComplete);
		OnRoundComplete.Broadcast(CompletedRounds);
	}
	else
	{
		SetState(ELY_PuzzleState::RoundFailed);
		OnPuzzleFailed.Broadcast();
	}

	if (bDone)
	{
		SetState(ELY_PuzzleState::AllComplete);
		MarkPuzzleSolved();
	}
	else if (bSuccess)
	{
		const float Hold = PuzzleConfig->RoundSuccessHoldDuration;
		if (Hold > 0.f)
		{
			GetWorldTimerManager().SetTimer(PlaybackTimer, this,
				&ALY_SequencePuzzleManager::SealAfterSuccess, Hold, false);
		}
		else
		{
			SealAfterSuccess();
		}
	}
	else
	{
		SetState(ELY_PuzzleState::Sealed);
		OnRoundSealed.Broadcast();
	}
}

void ALY_SequencePuzzleManager::SealAfterSuccess()
{
	SetPillarsSealed(true);
	SetState(ELY_PuzzleState::Sealed);
	OnRoundSealed.Broadcast();
}

void ALY_SequencePuzzleManager::ClearTimers()
{
	FTimerManager& Timers = GetWorldTimerManager();
	Timers.ClearTimer(PlaybackTimer);
	Timers.ClearTimer(ExpiryTimer);
	Timers.ClearTimer(DisplayTimer);
}

void ALY_SequencePuzzleManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (auto* Respawn = ULY_RespawnComponent::Find(this)) Respawn->OnRespawnStarted.RemoveAll(this);
	bReady = false;
	ClearTimers();
	RestorePlayer();
	for (ALY_FirePillar* Pillar : Pillars)
	{
		if (IsValid(Pillar))
		{
			Pillar->OnPillarPressed.RemoveAll(this);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void ALY_SequencePuzzleManager::InterruptRound()
{
	switch (PuzzleState)
	{
	case ELY_PuzzleState::ReleasingSeal:
	case ELY_PuzzleState::ShowingSequence:
	case ELY_PuzzleState::ReturningCamera:
	case ELY_PuzzleState::Countdown:
	case ELY_PuzzleState::WaitingInput:
	case ELY_PuzzleState::Evaluating:
		FinishRound(false);
		break;
	default:
		break;
	}
}
