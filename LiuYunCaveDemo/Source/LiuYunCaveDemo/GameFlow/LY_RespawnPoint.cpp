#include "GameFlow/LY_RespawnPoint.h"
#include "Components/ArrowComponent.h"

ALY_RespawnPoint::ALY_RespawnPoint()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Ground")));
#if WITH_EDITORONLY_DATA
	if (auto* Arrow = CreateEditorOnlyDefaultSubobject<UArrowComponent>(TEXT("Facing")))
	{
		Arrow->SetupAttachment(RootComponent);
		Arrow->SetRelativeLocation(FVector(0, 0, 12));
		Arrow->ArrowColor = FColor(70, 240, 175);
		Arrow->ArrowSize = 1.6f;
		Arrow->SetHiddenInGame(true);
	}
#endif
}
