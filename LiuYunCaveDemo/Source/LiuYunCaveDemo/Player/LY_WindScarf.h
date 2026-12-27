#pragma once

#include "CoreMinimal.h"
#include "LY_WindScarf.generated.h"

class USkeletalMeshComponent;

/** AnimeAdventurer 的围巾布料。只改变当前角色的模拟，不修改共享网格。 */
USTRUCT(BlueprintType)
struct FLY_WindScarf
{
	GENERATED_BODY()

	/** 指向完整角色网格内的布料资产。置空可停用。 */
	UPROPERTY(EditDefaultsOnly, Category="Scarf")
	FName ClothName = TEXT("SKM_M_AnimeAdventurer_Clothing_0");

	/** 风场稳定后布料的净向上加速度 (cm/s²)。 */
	UPROPERTY(EditAnywhere, Category="Scarf", meta=(ClampMin="0", ClampMax="1200"))
	float Lift = 335.f;

	UPROPERTY(EditAnywhere, Category="Scarf", meta=(ClampMin="0", ClampMax="2"))
	float WaveStrength = 1.f;

	UPROPERTY(EditAnywhere, Category="Scarf", meta=(ClampMin="0.05", Units="s"))
	float EnterSeconds = .48f;

	UPROPERTY(EditAnywhere, Category="Scarf", meta=(ClampMin="0.05", Units="s"))
	float ExitSeconds = .62f;

	void PrepareLocalMesh(USkeletalMeshComponent* Mesh) const;
	void Update(USkeletalMeshComponent* Mesh, bool bInWind, const FVector& Velocity, float DeltaSeconds);

private:
	float Influence = 0.f;
	FVector Drift = FVector::ZeroVector;
};
