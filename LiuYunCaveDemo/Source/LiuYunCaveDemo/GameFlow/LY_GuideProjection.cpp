#include "GameFlow/LY_GuideProjection.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "SceneView.h"

bool LY_GuideProjection::Project(APlayerController& Player, const FVector& Point, float EdgePadding, FMarker& Out)
{
	const ULocalPlayer* LocalPlayer = Player.GetLocalPlayer();
	if (!LocalPlayer || !LocalPlayer->ViewportClient) return false;
	FSceneViewProjectionData Data;
	if (!LocalPlayer->GetProjectionData(LocalPlayer->ViewportClient->Viewport, Data) || !Data.IsValidViewRectangle())
		return false;
	const float DPI = UWidgetLayoutLibrary::GetViewportScale(&Player);
	if (DPI <= 0.f) return false;

	// 固定宽高比的奖励镜头会留黑边。以实际画面裁剪箭头，再换算为全屏 Widget 的偏移。
	const FIntRect& Rect = Data.GetConstrainedViewRect();
	const FVector2D HalfSize = FVector2D(Rect.Size()) / (2.f * DPI);
	const FVector2D Center = FVector2D(Rect.Min) / DPI + HalfSize;
	const FVector2D Limits(FMath::Max(1., HalfSize.X - EdgePadding), FMath::Max(1., HalfSize.Y - EdgePadding));
	FVector2D Offset;
	const bool bInFront = FSceneView::ProjectWorldToScreen(Point, Rect, Data.ComputeViewProjectionMatrix(), Offset);
	if (bInFront)
	{
		if (!Player.PostProcessWorldToScreen(Point, Offset, false)) return false;
		Offset = Offset / DPI - Center;
	}
	else
	{
		// 背后目标直接投影会左右翻转。恰在正后方时，箭头朝下。
		FVector Eye;
		FRotator Rotation;
		Player.GetPlayerViewPoint(Eye, Rotation);
		const FVector Local = Rotation.UnrotateVector(Point - Eye);
		Offset = FVector2D(Local.Y, -Local.Z);
		if (Offset.IsNearlyZero()) Offset = FVector2D(0, 1);
	}
	Out.bOffscreen = !bInFront || FMath::Abs(Offset.X) > HalfSize.X || FMath::Abs(Offset.Y) > HalfSize.Y;
	const double Ratio = FMath::Max(FMath::Abs(Offset.X) / Limits.X, FMath::Abs(Offset.Y) / Limits.Y);
	if (Out.bOffscreen || Ratio > 1.) Offset /= Ratio;
	Out.Offset = Offset + Center - FVector2D(Data.GetViewRect().Size()) / (2.f * DPI);
	Out.Direction = Offset.GetSafeNormal();
	return true;
}
