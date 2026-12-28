#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LY_RespawnPoint.generated.h"

/** 原点放在脚下地面，箭头指向重生后的朝向。 */
UCLASS(Blueprintable)
class LIUYUNCAVEDEMO_API ALY_RespawnPoint : public AActor
{
	GENERATED_BODY()
public:
	ALY_RespawnPoint();
};
