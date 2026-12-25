#include "Mechanics/LY_Chest.h"

#include "Components/BoxComponent.h"
#include "Components/ChildActorComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Mechanics/LY_Seal.h"

ALY_Chest::ALY_Chest()
{
	InitialState = ELY_MechanicState::Dormant;
	InteractPrompt = NSLOCTEXT("LY", "OpenChestPrompt", "开启宝箱");

	ChestBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ChestBody"));
	ChestBody->SetupAttachment(SceneRoot);
	ChestBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ChestBody->SetGenerateOverlapEvents(false);

	ChestLid = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ChestLid"));
	ChestLid->SetupAttachment(ChestBody);
	ChestLid->SetRelativeLocation(FVector(0.f, -40.5f, 66.f));
	ChestLid->SetMobility(EComponentMobility::Movable);
	ChestLid->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ChestLid->SetGenerateOverlapEvents(false);

	BodyBox = CreateDefaultSubobject<UBoxComponent>(TEXT("BodyBox"));
	BodyBox->SetupAttachment(SceneRoot);
	BodyBox->InitBoxExtent(FVector(65.f, 42.5f, 47.5f));
	BodyBox->SetRelativeLocation(FVector(0.f, 0.f, 47.5f));
	BodyBox->SetGenerateOverlapEvents(false);
	BodyBox->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	BodyBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	BodyBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	BodyBox->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);

	// 只接收交互射线。加高检测区域不会挡住角色或相机弹簧臂。
	InteractionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionBox"));
	InteractionBox->SetupAttachment(SceneRoot);
	InteractionBox->InitBoxExtent(FVector(80.f, 60.f, 100.f));
	InteractionBox->SetRelativeLocation(FVector(0.f, 0.f, 100.f));
	InteractionBox->SetGenerateOverlapEvents(false);
	InteractionBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	InteractionBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Seal = CreateDefaultSubobject<UChildActorComponent>(TEXT("Seal"));
	Seal->SetupAttachment(SceneRoot);
	Seal->SetRelativeLocation(FVector(0.f, 0.f, 47.5f));
}

void ALY_Chest::BeginPlay()
{
	Super::BeginPlay();
	// 开局只同步外观和碰撞，不计作玩家解锁或开启。
	SyncChest(true);
	OnMechanicStateChanged.AddDynamic(this, &ALY_Chest::HandleChestState);
}

void ALY_Chest::Unlock()
{
	if (GetMechanicState() != ELY_MechanicState::Dormant)
	{
		return;
	}
	// 其他机关可能在自己的 BeginPlay 里先于宝箱恢复解谜进度。
	if (!HasActorBegunPlay())
	{
		InitialState = ELY_MechanicState::Available;
		return;
	}
	SetMechanicState(ELY_MechanicState::Available);
}

void ALY_Chest::Open()
{
	if (GetMechanicState() == ELY_MechanicState::Available)
	{
		SetMechanicState(ELY_MechanicState::Completed);
	}
}

void ALY_Chest::Interact_Implementation(AActor* Interactor)
{
	if (CanInteract_Implementation(Interactor))
	{
		Open();
	}
}

void ALY_Chest::SyncChest(bool bInstant)
{
	const bool bAvailable = GetMechanicState() == ELY_MechanicState::Available;
	InteractionBox->SetCollisionEnabled(bAvailable ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);

	if (ALY_Seal* Ring = Cast<ALY_Seal>(Seal->GetChildActor()))
	{
		if (bInstant)
		{
			Ring->SetInstant(!IsUnlocked());
		}
		else if (bAvailable)
		{
			Ring->ReleaseSeal();
		}
		else if (!IsUnlocked())
		{
			Ring->ActivateSeal();
		}
	}
}

void ALY_Chest::HandleChestState(ALY_MechanicBase* Mechanic, ELY_MechanicState NewState)
{
	SyncChest(false);
	if (NewState == ELY_MechanicState::Available)
	{
		OnChestUnlocked.Broadcast(this);
	}
	else if (NewState == ELY_MechanicState::Completed)
	{
		OnChestOpened.Broadcast(this);
	}
}
