#include "Player/LY_GuideWidget.h"


#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"

void ULY_GuideWidget::PlaceMarker(FVector2D Offset, FVector2D Direction, bool bOffscreen)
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
