#include "Mechanics/LY_Seal.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"

ALY_Seal::ALY_Seal()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot")));
	SealRing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SealRing"));
	SealRing->SetupAttachment(GetRootComponent());
	SealRing->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SealRing->SetGenerateOverlapEvents(false);
	SealRing->SetCastShadow(false);
	SetActorEnableCollision(false);
}

void ALY_Seal::BeginPlay()
{
	// Super 会执行蓝图 BeginPlay，让蓝图先创建动态材质实例。
	Super::BeginPlay();
	bVisualsReady = true;
	// 宿主与子 Actor 的 BeginPlay 顺序可能不同。未收到宿主状态时先隐藏。
	OnSealVisuals(bIsActive, true);
}

void ALY_Seal::ActivateSeal()
{
	ApplySealState(true, false);
}

void ALY_Seal::ReleaseSeal(bool bPlayDissolve)
{
	ApplySealState(false, !bPlayDissolve);
}

void ALY_Seal::SetInstant(bool bActive)
{
	ApplySealState(bActive, true);
}

void ALY_Seal::ApplySealState(bool bActive, bool bInstant)
{
	if (bHasInitialState && bIsActive == bActive && !bInstant)
	{
		return;
	}

	// 第一次通知是宿主同步开局状态，不播放显现或解封动画。
	const bool bSnap = bInstant || !bHasInitialState;
	bHasInitialState = true;
	bIsActive = bActive;
	if (bVisualsReady)
	{
		OnSealVisuals(bIsActive, bSnap);
	}
}
