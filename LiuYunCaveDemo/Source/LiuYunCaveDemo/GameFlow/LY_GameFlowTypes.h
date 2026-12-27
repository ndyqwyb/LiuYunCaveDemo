#pragma once

#include "CoreMinimal.h"
#include "LY_GameFlowTypes.generated.h"

UENUM(BlueprintType)
enum class ELY_FlowState : uint8
{
	Uninitialized,
	Initializing,
	Running,
	Completed,
	Error
};

/** 顺序为初始化、同步和启动顺序。关闭时逆序执行。 */
UENUM(BlueprintType)
enum class ELY_FlowFeature : uint8
{
	Chests,
	Objectives,
	ChestGuide,
	ObjectiveGuide,
	Respawn,
	Completion,
	Count UMETA(Hidden)
};
