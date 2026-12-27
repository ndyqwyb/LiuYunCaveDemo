#pragma once

#include "CoreMinimal.h"

class APlayerController;

namespace LY_GuideProjection
{
	/** 相对于全屏 UMG 中心的布局坐标。箭头只在目标离屏时出现。 */
	struct FMarker
	{
		FVector2D Offset = FVector2D::ZeroVector;
		FVector2D Direction = FVector2D::ZeroVector;
		bool bOffscreen = false;
	};

	bool Project(APlayerController& Player, const FVector& Point, float EdgePadding, FMarker& Out);
}
