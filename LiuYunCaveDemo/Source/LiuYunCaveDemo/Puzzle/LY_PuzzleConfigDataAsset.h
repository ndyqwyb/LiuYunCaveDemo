#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LY_PuzzleConfigDataAsset.generated.h"

/** 记忆谜题参数。两个数组按轮次一一对应。 */
UCLASS(BlueprintType)
class LIUYUNCAVEDEMO_API ULY_PuzzleConfigDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LY|Puzzle", meta = (ClampMin = "1"))
	TArray<int32> RoundLengths = { 3, 4, 5 };

	/** 每轮时限（秒）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LY|Puzzle", meta = (ClampMin = "1"))
	TArray<float> RoundTimeLimits = { 40.f, 55.f, 70.f };

	/** 从按下开关到第一根方碑亮起的总时长，包含切镜和解封。演示最早在两者结束后开始。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LY|Puzzle", meta = (ClampMin = "0", Units = "s"))
	float DemonstrationStartDelay = 2.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LY|Puzzle", meta = (ClampMin = "0.01", Units = "s"))
	float FlashDuration = 2.f;

	/** 非最终轮成功后，已点亮的方碑保持多久再熄灭并封印。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LY|Puzzle", meta = (ClampMin = "0", Units = "s"))
	float RoundSuccessHoldDuration = 0.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LY|Puzzle", meta = (ClampMin = "0", Units = "s"))
	float GapDuration = 0.3f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LY|Puzzle")
	bool bAllowRandom = true;
};
