#include "Mechanics/LY_BridgeConsole.h"
#include "Camera/CameraActor.h"
#include "Components/BoxComponent.h"
#include "Components/ChildActorComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Mechanics/LY_RotatingBridge.h"
#include "Mechanics/LY_Seal.h"

ALY_BridgeConsole::ALY_BridgeConsole()
{
	bOneShot = false;
	InteractionMode = ELY_InteractionMode::Double;
	UpperPrompt = NSLOCTEXT("LY", "BridgeCounterclockwisePrompt", "逆时针旋转 90°");
	LowerPrompt = NSLOCTEXT("LY", "BridgeClockwisePrompt", "顺时针旋转 90°");
	InteractPrompt = NSLOCTEXT("LY", "BridgeConsole", "转动光桥");
	ConsoleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ConsoleMesh"));
	ConsoleMesh->SetupAttachment(SceneRoot);
	ConsoleMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Seal = CreateDefaultSubobject<UChildActorComponent>(TEXT("Seal"));
	Seal->SetupAttachment(SceneRoot);
	Seal->SetRelativeLocation(FVector(0.f, 0.f, 55.f));

	BodyBox = CreateDefaultSubobject<UBoxComponent>(TEXT("BodyBox"));
	BodyBox->SetupAttachment(SceneRoot);
	BodyBox->InitBoxExtent(FVector(48, 47, 68));
	BodyBox->SetRelativeLocation(FVector(0, 0, 68));
	BodyBox->SetGenerateOverlapEvents(false);
	BodyBox->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	BodyBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	BodyBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	BodyBox->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);

	InteractionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionBox"));
	InteractionBox->SetupAttachment(SceneRoot);
	InteractionBox->InitBoxExtent(FVector(65, 62, 94));
	InteractionBox->SetRelativeLocation(FVector(0, 0, 94));
	InteractionBox->SetGenerateOverlapEvents(false);
	InteractionBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

void ALY_BridgeConsole::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ConsoleMesh->SetStaticMesh(ConsoleModel);
	UpdateAppearance(InitialState == ELY_MechanicState::Available);
}

void ALY_BridgeConsole::UpdateAppearance(bool bAvailable)
{
	ConsoleMesh->SetMaterial(0, bAvailable ? nullptr : LockedMaterial.Get());
	InteractionBox->SetCollisionEnabled(bAvailable ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

void ALY_BridgeConsole::BeginPlay()
{
	Super::BeginPlay();
	OnMechanicStateChanged.AddDynamic(this, &ALY_BridgeConsole::HandleState);
	UpdateAppearance(GetMechanicState() == ELY_MechanicState::Available);
	if (ALY_Seal* Ring = Cast<ALY_Seal>(Seal->GetChildActor()))
	{
		Ring->SetInstant(GetMechanicState() == ELY_MechanicState::Dormant);
	}

	if (!IsValid(TargetBridge))
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: TargetBridge is missing"), *GetName());
	}
}

void ALY_BridgeConsole::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	OnMechanicStateChanged.RemoveDynamic(this, &ALY_BridgeConsole::HandleState);
	Super::EndPlay(EndPlayReason);
}

void ALY_BridgeConsole::InitializeRewardLock(bool bLocked)
{
	InitialState = bLocked ? ELY_MechanicState::Dormant : ELY_MechanicState::Available;
	if (HasActorBegunPlay())
	{
		// 开局同步不播重封或解封动画。
		if (ALY_Seal* Ring = Cast<ALY_Seal>(Seal->GetChildActor()))
		{
			Ring->SetInstant(bLocked);
		}
		SetMechanicState(InitialState);
	}
}

void ALY_BridgeConsole::Unlock()
{
	if (!HasActorBegunPlay())
	{
		InitialState = ELY_MechanicState::Available;
		return;
	}
	if (GetMechanicState() == ELY_MechanicState::Dormant)
	{
		SetMechanicState(ELY_MechanicState::Available);
	}
}

void ALY_BridgeConsole::HandleState(ALY_MechanicBase*, ELY_MechanicState State)
{
	UpdateAppearance(State == ELY_MechanicState::Available);
	if (ALY_Seal* Ring = Cast<ALY_Seal>(Seal->GetChildActor()))
	{
		if (State == ELY_MechanicState::Dormant)
		{
			Ring->ActivateSeal();
		}
		else
		{
			Ring->ReleaseSeal();
		}
	}
}

bool ALY_BridgeConsole::CanInteract_Implementation(AActor* Interactor) const
{
	return Super::CanInteract_Implementation(Interactor) && IsValid(TargetBridge) && !TargetBridge->IsSequenceRunning();
}

TArray<FText> ALY_BridgeConsole::GetInteractOptions_Implementation(AActor* Interactor) const
{
	if (!IsValid(TargetBridge))
	{
		return {};
	}
	TArray<FText> Options = Super::GetInteractOptions_Implementation(Interactor);
	const ALY_BridgeConsole* Defaults = GetDefault<ALY_BridgeConsole>();
	// 清空一行时恢复对应方向的默认文案，不改变选项与旋转方向的映射。
	if (Options.Num() == 2)
	{
		if (Options[0].IsEmptyOrWhitespace()) Options[0] = Defaults->UpperPrompt;
		if (Options[1].IsEmptyOrWhitespace()) Options[1] = Defaults->LowerPrompt;
	}
	return Options;
}

bool ALY_BridgeConsole::InteractOption_Implementation(AActor* Interactor, int32 OptionIndex)
{
	return (OptionIndex == 0 || OptionIndex == 1) && CanInteract_Implementation(Interactor)
		&& TargetBridge->RotateStep(OptionIndex == 0 ? -1 : 1, IsValid(ShotCamera) ? ShotCamera.Get() : nullptr);
}

void ALY_BridgeConsole::Interact_Implementation(AActor* Interactor)
{
	InteractOption_Implementation(Interactor, 0);
}
