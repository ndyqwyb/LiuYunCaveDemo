#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "LY_PlayerAnimInstance.generated.h"

/** 游戏线程采样方向，WindFloat 内的骨骼节点只读取旋转。 */
UCLASS()
class LIUYUNCAVEDEMO_API ULY_PlayerAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	UPROPERTY(EditDefaultsOnly, Category="LY|Wind Lean", meta=(ClampMin="0", ClampMax="45", Units="deg"))
	float SideLean = 25.f;

	UPROPERTY(EditDefaultsOnly, Category="LY|Wind Lean", meta=(ClampMin="0", ClampMax="45", Units="deg"))
	float ForwardLean = 12.f;

	UPROPERTY(EditDefaultsOnly, Category="LY|Wind Lean", meta=(ClampMin="0", ClampMax="30", Units="deg"))
	float BackwardLean = 10.f;

	UPROPERTY(EditDefaultsOnly, Category="LY|Wind Lean", meta=(ClampMin="0.01", Units="s"))
	float LeanInSeconds = .18f;

	UPROPERTY(EditDefaultsOnly, Category="LY|Wind Lean", meta=(ClampMin="0.01", Units="s"))
	float RecoverSeconds = .35f;

	UPROPERTY(Transient, BlueprintReadOnly, Category="LY|Wind Lean")
	FRotator WindPelvis = FRotator::ZeroRotator;

	UPROPERTY(Transient, BlueprintReadOnly, Category="LY|Wind Lean")
	FRotator WindSpine = FRotator::ZeroRotator;

	UPROPERTY(Transient, BlueprintReadOnly, Category="LY|Wind Lean")
	FRotator WindShoulders = FRotator::ZeroRotator;

	UPROPERTY(Transient, BlueprintReadOnly, Category="LY|Wind Lean")
	FRotator WindHead = FRotator::ZeroRotator;

private:
	FVector2D Lean = FVector2D::ZeroVector;
};
