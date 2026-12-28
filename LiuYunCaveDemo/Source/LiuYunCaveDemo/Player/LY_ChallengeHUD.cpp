#include "Player/LY_ChallengeHUD.h"
#include "TimerManager.h"
#include "Components/Overlay.h"
#include "GameFlow/LY_GameFlowManager.h"
#include "Kismet/GameplayStatics.h"

void ULY_ChallengeHUD::NativeConstruct()
{
	Super::NativeConstruct();
	Manager = Cast<ALY_GameFlowManager>(UGameplayStatics::GetActorOfClass(this, ALY_GameFlowManager::StaticClass()));
	if (!Manager.IsValid()) return;
	auto Changed = FFieldValueChangedDelegate::CreateWeakLambda(this,
		[this](UObject*, UE::FieldNotification::FFieldId) {
			// FieldNotify 在 Slate 同步前发出，合并同帧显隐，下一帧读取最终状态。
			if (!PendingUpdate.IsValid())
				PendingUpdate = GetWorld()->GetTimerManager().SetTimerForNextTick(this, &ULY_ChallengeHUD::UpdateTimerVisibility);
		});
	Overlay_Timer->AddFieldValueChangedDelegate(FFieldNotificationClassDescriptor::Visibility, Changed);
	AddFieldValueChangedDelegate(FFieldNotificationClassDescriptor::Visibility, Changed);
	UpdateTimerVisibility();
}

void ULY_ChallengeHUD::UpdateTimerVisibility()
{
	PendingUpdate.Invalidate();
	if (Manager.IsValid()) Manager->SetTimedChallengeVisible(this, IsVisible() && Overlay_Timer->IsVisible());
}

void ULY_ChallengeHUD::NativeDestruct()
{
	if (GetWorld()) GetWorld()->GetTimerManager().ClearTimer(PendingUpdate);
	Overlay_Timer->RemoveAllFieldValueChangedDelegates(this);
	RemoveAllFieldValueChangedDelegates(this);
	if (Manager.IsValid()) Manager->SetTimedChallengeVisible(this, false);
	Manager.Reset();
	Super::NativeDestruct();
}
