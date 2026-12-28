#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LY_KillVolume.generated.h"

class UBoxComponent;

UCLASS(Blueprintable)
class LIUYUNCAVEDEMO_API ALY_KillVolume : public AActor
{
	GENERATED_BODY()
public:
	ALY_KillVolume();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LY|Respawn")
	TObjectPtr<UBoxComponent> Box;

	virtual void NotifyActorBeginOverlap(AActor* Other) override;
};
