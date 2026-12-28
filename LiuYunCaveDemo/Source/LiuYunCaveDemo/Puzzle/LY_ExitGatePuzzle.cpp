#include "Puzzle/LY_ExitGatePuzzle.h"
#include "Mechanics/LY_Chest.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ALY_ExitGatePuzzle::ALY_ExitGatePuzzle()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Red(TEXT("/Game/Dev/MI_LY_Blockout_Red.MI_LY_Blockout_Red"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Green(TEXT("/Game/Dev/MI_LY_Blockout_Green.MI_LY_Blockout_Green"));
	OpenMaterial = Green.Object;
	auto Part = [this](FName Name, FVector Location, FVector Dimensions)
	{
		auto* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Mesh->SetupAttachment(RootComponent);
		Mesh->SetStaticMesh(Cube.Object);
		Mesh->SetMaterial(0, Red.Object);
		Mesh->SetRelativeLocation(Location);
		Mesh->SetRelativeScale3D(Dimensions / 100.);
		Mesh->SetCollisionProfileName(TEXT("BlockAll"));
		Mesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Mesh->SetGenerateOverlapEvents(false);
		return Mesh;
	};
	LeftPost = Part(TEXT("LeftPost"), {0,-145,155}, {52,30,310});
	RightPost = Part(TEXT("RightPost"), {0,145,155}, {52,30,310});
	Lintel = Part(TEXT("Lintel"), {0,0,325}, {52,320,30});
	Blocker = Part(TEXT("Blocker"), {0,0,155}, {30,260,310});

	// 检测面比阻挡面更靠内，贴着锁住的门等待不会在解锁瞬间误判进入。
	EntranceTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("EntranceTrigger"));
	EntranceTrigger->SetupAttachment(RootComponent);
	EntranceTrigger->SetRelativeLocation(FVector(0,0,155));
	EntranceTrigger->InitBoxExtent(FVector(5,128,153));
	EntranceTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EntranceTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	EntranceTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	EntranceTrigger->SetGenerateOverlapEvents(true);
	EntranceTrigger->SetCanEverAffectNavigation(false);
}

void ALY_ExitGatePuzzle::BeginPlay()
{
	Super::BeginPlay();
	TSet<ALY_Chest*> Seen;
	for (int32 Index = 0; Index < RequiredChests.Num(); ++Index)
	{
		ALY_Chest* Chest = RequiredChests[Index];
		if (!IsValid(Chest) || Seen.Contains(Chest))
		{
			UE_LOG(LogTemp, Warning, TEXT("%s: RequiredChests[%d] missing or duplicated, gate remains locked."), *GetName(), Index);
			return;
		}
		Seen.Add(Chest);
	}
	EntranceTrigger->OnComponentBeginOverlap.AddUniqueDynamic(this, &ALY_ExitGatePuzzle::HandleEntry);
	// 兼容关卡加载时已经开启的宝箱，不依赖各 Actor 的 BeginPlay 顺序。
	for (ALY_Chest* Chest : RequiredChests)
		Chest->OnMechanicStateChanged.AddUniqueDynamic(this, &ALY_ExitGatePuzzle::HandleChestState);
	TryOpen();
}

void ALY_ExitGatePuzzle::HandleChestState(ALY_MechanicBase*, ELY_MechanicState State)
{
	if (State == ELY_MechanicState::Completed) TryOpen();
}

void ALY_ExitGatePuzzle::TryOpen()
{
	if (bIsOpen) return;
	for (const ALY_Chest* Chest : RequiredChests)
		if (!IsValid(Chest) || !Chest->IsOpened()) return;

	bIsOpen = true;
	UnbindChests();
	for (auto* Part : {LeftPost.Get(), RightPost.Get(), Lintel.Get()})
		Part->SetMaterial(0, OpenMaterial);
	Blocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Blocker->SetHiddenInGame(true);
	EntranceTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

void ALY_ExitGatePuzzle::HandleEntry(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent* OtherComp,
	int32, bool, const FHitResult&)
{
	auto* Player = Cast<ACharacter>(Other);
	const auto* PC = GetWorld()->GetFirstPlayerController();
	if (!bIsOpen || IsPuzzleSolved() || !Player || !PC || PC->GetPawn() != Player ||
		OtherComp != Player->GetCapsuleComponent()) return;
	EntranceTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MarkPuzzleSolved();
}

void ALY_ExitGatePuzzle::UnbindChests()
{
	for (ALY_Chest* Chest : RequiredChests)
		if (IsValid(Chest)) Chest->OnMechanicStateChanged.RemoveDynamic(this, &ALY_ExitGatePuzzle::HandleChestState);
}

void ALY_ExitGatePuzzle::EndPlay(const EEndPlayReason::Type Reason)
{
	UnbindChests();
	EntranceTrigger->OnComponentBeginOverlap.RemoveDynamic(this, &ALY_ExitGatePuzzle::HandleEntry);
	Super::EndPlay(Reason);
}

#if WITH_EDITOR
void ALY_ExitGatePuzzle::TestOpenNextChest()
{
	if (GetWorld()->WorldType != EWorldType::PIE || !HasActorBegunPlay() || bIsOpen) return;
	for (ALY_Chest* Chest : RequiredChests)
	{
		if (!IsValid(Chest) || Chest->IsOpened()) continue;
		Chest->Unlock();
		Chest->Open();
		return;
	}
}
#endif
