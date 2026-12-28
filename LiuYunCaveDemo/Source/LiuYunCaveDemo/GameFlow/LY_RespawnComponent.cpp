#include "GameFlow/LY_RespawnComponent.h"
#include "GameFlow/LY_GameFlowManager.h"
#include "GameFlow/LY_ObjectiveComponent.h"
#include "Player/LY_PlayerCharacter.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ULY_RespawnComponent::ULY_RespawnComponent()
{
	Feature = ELY_FlowFeature::Respawn;
}

ULY_RespawnComponent* ULY_RespawnComponent::Find(const UObject* Context)
{
	auto* Manager = Cast<ALY_GameFlowManager>(UGameplayStatics::GetActorOfClass(Context, ALY_GameFlowManager::StaticClass()));
	return Manager && Manager->bEnableRespawn ? Manager->RespawnComponent.Get() : nullptr;
}

void ULY_RespawnComponent::SyncInitialState()
{
	Objectives = GetFlowManager()->ObjectiveComponent;
	auto* Player = Cast<ALY_PlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Player) return;
	InitialSpawn = Player->GetActorTransform();
	bHasSpawn = true;
#if WITH_EDITOR
	// 在第一项条件开始监听前定位，避免原出生点误触 ReachArea。
	const int32 Index = Objectives->GetCompletedObjectiveCount();
	if (GetWorld()->WorldType == EWorldType::PIE && Index > 0 && Objectives->Objectives.IsValidIndex(Index))
	{
		Player->SuspendGameplay();
		Place(Player, Objectives->Objectives[Index].RespawnPoint);
		Player->ResumeGameplay();
	}
#endif
}

void ULY_RespawnComponent::StartFlow()
{
	Objectives->OnObjectiveActivated.AddUniqueDynamic(this, &ULY_RespawnComponent::UpdatePoint);
	Objectives->OnAllObjectivesCompleted.AddUniqueDynamic(this, &ULY_RespawnComponent::UseFinalPoint);
	UpdatePoint(Objectives->GetCurrentObjectiveID());
}

void ULY_RespawnComponent::UpdatePoint(FName ID)
{
	FLY_Objective Step;
	if (Objectives->GetCurrentObjective(Step)) CurrentPoint = Step.RespawnPoint;
	else if (Objectives->AreAllObjectivesCompleted()) UseFinalPoint();
}

void ULY_RespawnComponent::UseFinalPoint()
{
	CurrentPoint = Objectives->GetLastRespawnPoint();
}

void ULY_RespawnComponent::Schedule(float Delay, void (ULY_RespawnComponent::*Callback)())
{
	auto& Timers = GetWorld()->GetTimerManager();
	if (Delay > 0.f) Timers.SetTimer(Timer, this, Callback, Delay, false);
	else Timer = Timers.SetTimerForNextTick(this, Callback);
}

bool ULY_RespawnComponent::RequestRespawn(ALY_PlayerCharacter* Player)
{
	if (GetFlowManager()->FlowState == ELY_FlowState::Completed) return false;
	if (!IsValid(Player) || !Player->IsPlayerControlled() || !Objectives.IsValid()) return false;
	if (bRespawning) return Character.Get() == Player;
	auto* PC = Cast<APlayerController>(Player->GetController());
	if (!PC || PC != GetWorld()->GetFirstPlayerController() || (!IsValid(CurrentPoint) && !bHasSpawn)) return false;
	Character = Player;
	Controller = PC;
	Destination = CurrentPoint;
	bRespawning = true;
	// 让过场和挑战先释放各自持有的输入锁。
	OnRespawnStarted.Broadcast();
	Player->DisableInput(PC);
	PC->SetIgnoreMoveInput(true);
	PC->SetIgnoreLookInput(true);
	Player->SuspendGameplay();
	GetFlowManager()->SetRespawnHidden(true);
	if (auto* Camera = PC->PlayerCameraManager.Get())
		Camera->StartCameraFade(0, 1, FadeOutTime, FLinearColor::Black, false, true);
	Schedule(FadeOutTime, &ULY_RespawnComponent::MovePlayer);
	return true;
}

bool ULY_RespawnComponent::Place(ALY_PlayerCharacter* Player, AActor* Point)
{
	auto* PC = Cast<APlayerController>(Player->GetController());
	if (!PC) return false;
	FRotator Facing(0, IsValid(Point) ? Point->GetActorRotation().Yaw : InitialSpawn.Rotator().Yaw, 0);
	const FVector Lift(0, 0, Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 3.f);
	if (!IsValid(Point) || !Player->TeleportTo(Point->GetActorLocation() + Lift, Facing))
	{
		UE_LOG(LogTemp, Warning, TEXT("Respawn point %s unavailable, using initial spawn"), *GetNameSafe(Point));
		Facing.Yaw = InitialSpawn.Rotator().Yaw;
		if (!bHasSpawn || !Player->TeleportTo(InitialSpawn.GetLocation(), Facing)) return false;
	}
	PC->SetViewTarget(Player);
	PC->SetControlRotation(Facing);
	if (PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
	return true;
}

void ULY_RespawnComponent::MovePlayer()
{
	if (!Character.IsValid() || !Controller.IsValid() || Controller->GetPawn() != Character.Get() ||
		!Place(Character.Get(), Destination.Get()))
	{
		Finish();
		return;
	}
	Schedule(BlackTime, &ULY_RespawnComponent::FadeIn);
}

void ULY_RespawnComponent::FadeIn()
{
	if (Controller.IsValid() && Controller->PlayerCameraManager)
		Controller->PlayerCameraManager->StartCameraFade(1, 0, FadeInTime, FLinearColor::Black);
	Schedule(FadeInTime, &ULY_RespawnComponent::Finish);
}

void ULY_RespawnComponent::Finish()
{
	if (!bRespawning) return;
	if (Controller.IsValid())
	{
		if (Controller->PlayerCameraManager) Controller->PlayerCameraManager->StopCameraFade();
		Controller->SetIgnoreMoveInput(false);
		Controller->SetIgnoreLookInput(false);
		if (Character.IsValid() && Controller->GetPawn() == Character.Get()) Character->EnableInput(Controller.Get());
	}
	if (Character.IsValid()) Character->ResumeGameplay();
	Character.Reset();
	Controller.Reset();
	Destination.Reset();
	bRespawning = false;
	GetFlowManager()->SetRespawnHidden(false);
	OnRespawnFinished.Broadcast();
}

FString ULY_RespawnComponent::GetDebugSummary() const
{
	return bRespawning ? TEXT("Respawning") : GetNameSafe(CurrentPoint);
}

void ULY_RespawnComponent::ShutdownFlow()
{
	GetWorld()->GetTimerManager().ClearTimer(Timer);
	Finish();
	if (Objectives.IsValid())
	{
		Objectives->OnObjectiveActivated.RemoveDynamic(this, &ULY_RespawnComponent::UpdatePoint);
		Objectives->OnAllObjectivesCompleted.RemoveDynamic(this, &ULY_RespawnComponent::UseFinalPoint);
	}
	Objectives.Reset();
	CurrentPoint = nullptr;
	bHasSpawn = false;
}
