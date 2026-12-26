#include "Player/LY_ChestGuideWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"

void ULY_ChestGuideWidget::PlaceMarker(FVector2D Offset, FVector2D Direction, bool bOffscreen)
{
	Marker->SetRenderTranslation(Offset);
	Arrow->SetVisibility(bOffscreen ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (bOffscreen)
	{
		const float Angle = FMath::RadiansToDegrees(FMath::Atan2(Direction.Y, Direction.X));
		Arrow->SetRenderTransformAngle(Angle);
		// 箭头与图标中心的间距在 Designer 中用 Arrow 的 X 偏移控制。
		const FVector2D Rest = CastChecked<UCanvasPanelSlot>(Arrow->Slot)->GetPosition();
		Arrow->SetRenderTranslation(Direction * Rest.Size() - Rest);
	}
}

void ULY_ChestGuideWidget::StartReveal()
{
	PlayAnimation(AnimAppear);
}

void ULY_ChestGuideWidget::ResetReveal()
{
	StopAnimation(AnimAppear);
	ChestIcon->SetRenderOpacity(1.f);
	ChestIcon->SetRenderScale(FVector2D(1, 1));
	Diamond->SetRenderOpacity(0.f);
	Flash->SetRenderOpacity(0.f);
}
