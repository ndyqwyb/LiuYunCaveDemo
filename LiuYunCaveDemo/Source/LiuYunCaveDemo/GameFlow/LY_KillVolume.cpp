#include "GameFlow/LY_KillVolume.h"
#include "Components/BoxComponent.h"
#include "Player/LY_PlayerCharacter.h"
#include "GameFlow/LY_RespawnComponent.h"

ALY_KillVolume::ALY_KillVolume()
{
	PrimaryActorTick.bCanEverTick = false;
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("DeathZone"));
	SetRootComponent(Box);
	Box->InitBoxExtent(FVector(500, 500, 100));
	Box->ShapeColor = FColor(255, 52, 52);
	Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Box->SetGenerateOverlapEvents(true);
	Box->SetCanEverAffectNavigation(false);
	Box->SetHiddenInGame(true);
}

void ALY_KillVolume::NotifyActorBeginOverlap(AActor* Other)
{
	Super::NotifyActorBeginOverlap(Other);
	if (auto* Player = Cast<ALY_PlayerCharacter>(Other))
		if (auto* Respawn = ULY_RespawnComponent::Find(this))
			Respawn->RequestRespawn(Player);
}
