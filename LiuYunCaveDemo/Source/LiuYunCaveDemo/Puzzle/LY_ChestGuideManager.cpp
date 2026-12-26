#include "Puzzle/LY_ChestGuideManager.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Mechanics/LY_Chest.h"
#include "Player/LY_ChestGuideWidget.h"
#include "Components/SceneComponent.h"

ALY_ChestGuideManager::ALY_ChestGuideManager()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
}

void ALY_ChestGuideManager::BeginPlay()
{
	Super::BeginPlay();
	if (!GuideWidgetClass || TrackedChests.IsEmpty() || GetNetMode() == NM_DedicatedServer)
	{
		SetActorTickEnabled(false);
		return;
	}

	// 每个世界只保留一份 HUD，避免误放两个总控时图标重叠。
	for (TActorIterator<ALY_ChestGuideManager> It(GetWorld()); It; ++It)
	{
		if (*It != this && It->bActiveGuide)
		{
			UE_LOG(LogTemp, Warning, TEXT("%s: chest guide already active on %s, ignoring duplicate."), *GetName(), *It->GetName());
			SetActorTickEnabled(false);
			return;
		}
	}

	for (ALY_Chest* Chest : TrackedChests)
	{
		if (!IsValid(Chest)) continue;
		bActiveGuide = true;
		Chest->OnChestUnlocked.AddUniqueDynamic(this, &ALY_ChestGuideManager::RefreshChest);
		Chest->OnChestOpened.AddUniqueDynamic(this, &ALY_ChestGuideManager::RefreshChest);
	}
	bInitialSync = true;
	SetActorTickEnabled(bActiveGuide);
}

void ALY_ChestGuideManager::RefreshChest(ALY_Chest* Chest)
{
	if (Chest->IsUnlocked() && !Chest->IsOpened()) Candidates.AddUnique(Chest);
	else Candidates.Remove(Chest);
	SetActorTickEnabled(true);
}

ALY_Chest* ALY_ChestGuideManager::GetGuideTarget() const
{
	return Target.Get();
}

ALY_Chest* ALY_ChestGuideManager::ChooseTarget(const FVector& Origin) const
{
	double BestDistance = TNumericLimits<double>::Max();
	double CurrentDistance = BestDistance;
	ALY_Chest* Best = nullptr;
	for (auto Entry : Candidates)
	{
		ALY_Chest* Chest = Entry.Get();
		if (!Chest || !Chest->IsUnlocked() || Chest->IsOpened()) continue;
		const double Distance = FVector::Distance(Origin, Chest->GetActorLocation());
		if (Entry == Target) CurrentDistance = Distance;
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = Chest;
		}
	}
	if (Best && (CurrentDistance <= BestDistance || CurrentDistance - BestDistance < SwitchBufferDistance))
	{
		return Target.Get();
	}
	return Best;
}

bool ALY_ChestGuideManager::ProjectMarker(APlayerController* PC, const ALY_Chest* Chest) const
{
	int32 Width, Height;
	PC->GetViewportSize(Width, Height);
	const float DPI = UWidgetLayoutLibrary::GetViewportScale(PC);
	if (Width <= 0 || Height <= 0 || DPI <= 0.f) return false;
	const FVector2D Center = FVector2D(Width, Height) / (2.f * DPI);
	const FVector2D Limits(FMath::Max(1., Center.X - EdgePadding), FMath::Max(1., Center.Y - EdgePadding));
	const FVector Point = Chest->GetActorLocation() + FVector(0, 0, MarkerHeight);
	FVector2D Offset;
	const bool bInFront = PC->ProjectWorldLocationToScreen(Point, Offset);
	if (bInFront)
	{
		Offset = Offset / DPI - Center;
	}
	else
	{
		// 背后目标不能直接用透视投影，否则左右方向会颠倒。
		FVector Eye;
		FRotator Rotation;
		PC->GetPlayerViewPoint(Eye, Rotation);
		const FVector Local = Rotation.UnrotateVector(Point - Eye);
		Offset = FVector2D(Local.Y, -Local.Z);
		if (Offset.IsNearlyZero()) Offset = FVector2D(0, 1);
	}
	// 靠近边缘时先保留图标的安全距离，实际移出屏幕后才显示方向箭头。
	const bool bOutside = !bInFront || FMath::Abs(Offset.X) > Center.X || FMath::Abs(Offset.Y) > Center.Y;
	const double Ratio = FMath::Max(FMath::Abs(Offset.X) / Limits.X, FMath::Abs(Offset.Y) / Limits.Y);
	if (bOutside || Ratio > 1.) Offset /= Ratio;
	Guide->PlaceMarker(Offset, Offset.GetSafeNormal(), bOutside);
	return true;
}

void ALY_ChestGuideManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bInitialSync)
	{
		// 等关卡中各宝箱完成 BeginPlay，再读取初始状态。
		bInitialSync = false;
		for (ALY_Chest* Chest : TrackedChests)
		{
			if (IsValid(Chest)) RefreshChest(Chest);
		}
	}
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	Target = Pawn ? ChooseTarget(Pawn->GetActorLocation()) : nullptr;
	if (!Target.IsValid() || !PC || !PC->IsLocalController() || !Pawn->InputEnabled() || PC->GetViewTarget() != Pawn)
	{
		if (Guide && Guide->IsVisible())
		{
			Guide->ResetReveal();
			Guide->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (!Target.IsValid())
		{
			Displayed.Reset();
			// 等待解封事件唤醒。玩家暂未生成时保留已有候选。
			if (Pawn || Candidates.IsEmpty()) SetActorTickEnabled(false);
		}
		return;
	}
	if (!Guide && GuideWidgetClass)
	{
		Guide = CreateWidget<ULY_ChestGuideWidget>(PC, GuideWidgetClass);
		if (Guide) Guide->AddToViewport();
	}
	if (!Guide) return;

	const float Step = SwitchFadeTime > 0.f ? DeltaTime / SwitchFadeTime : 1.f;
	if (Displayed.IsExplicitlyNull())
	{
		Displayed = Target;
		Alpha = 1.f;
		Guide->StartReveal();
	}
	else if (Displayed != Target)
	{
		Alpha = Displayed.IsValid() && Guide->IsVisible() ? FMath::Max(0.f, Alpha - Step) : 0.f;
		if (Alpha == 0.f)
		{
			Guide->ResetReveal();
			Displayed = Target;
			if (SwitchFadeTime <= 0.f) Alpha = 1.f;
		}
	}
	else
	{
		Alpha = FMath::Min(1.f, Alpha + Step);
	}
	Guide->SetRenderOpacity(Alpha);
	Guide->SetVisibility(ProjectMarker(PC, Displayed.Get()) ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void ALY_ChestGuideManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	bActiveGuide = false;
	for (ALY_Chest* Chest : TrackedChests)
	{
		if (IsValid(Chest))
		{
			Chest->OnChestUnlocked.RemoveDynamic(this, &ALY_ChestGuideManager::RefreshChest);
			Chest->OnChestOpened.RemoveDynamic(this, &ALY_ChestGuideManager::RefreshChest);
		}
	}
	Candidates.Reset();
	Target.Reset();
	Displayed.Reset();
	if (Guide) Guide->RemoveFromParent();
	Guide = nullptr;
	Super::EndPlay(EndPlayReason);
}
