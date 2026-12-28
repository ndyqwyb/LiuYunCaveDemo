#include "GameFlow/LY_ChestGuideComponent.h"
#include "GameFlow/LY_ChestComponent.h"
#include "GameFlow/LY_GameFlowManager.h"
#include "GameFlow/LY_GuideProjection.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Mechanics/LY_Chest.h"
#include "Player/LY_ChestGuideWidget.h"

ULY_ChestGuideComponent::ULY_ChestGuideComponent()
{
	Feature = ELY_FlowFeature::ChestGuide;
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

FString ULY_ChestGuideComponent::ValidateConfiguration() const
{
	if (!GuideWidgetClass || GuideWidgetClass->HasAnyClassFlags(CLASS_Abstract)) return TEXT("Missing or abstract GuideWidgetClass");
	return {};
}

void ULY_ChestGuideComponent::InitializeFlow()
{
	GetFlowManager()->OnGuideVisibilityChanged.AddUObject(this, &ULY_ChestGuideComponent::UpdateTick);
	Chests = CastChecked<ULY_ChestComponent>(GetFlowManager()->GetFlowComponent(ELY_FlowFeature::Chests));
	Chests->OnChestStateChanged.AddUniqueDynamic(this, &ULY_ChestGuideComponent::HandleChestChanged);
}

void ULY_ChestGuideComponent::SyncInitialState()
{
	Candidates.Reset();
	for (const auto& Pair : Chests->GetRegistry())
	{
		const auto& Entry = Pair.Value;
		if (Entry.bEnableGuide && IsValid(Entry.ChestActor) && Entry.ChestActor->GetMechanicState() == ELY_MechanicState::Available)
			Candidates.Add(Entry.ChestID, Entry.ChestActor.Get());
	}
}

void ULY_ChestGuideComponent::StartFlow()
{
	bStarted = GetNetMode() != NM_DedicatedServer;
	UpdateTick();
}

void ULY_ChestGuideComponent::HandleChestChanged(int32 ChestID, ALY_Chest* ChestActor, ELY_MechanicState CurrentState)
{
	if (!Chests) return;
	const auto* Entry = Chests->GetRegistry().Find(ChestID);
	if (!Entry || !Entry->bEnableGuide) return;

	// 其他监听者可能在解封回调内立即开箱。
	if (CurrentState == ELY_MechanicState::Available && IsValid(ChestActor) && !ChestActor->IsOpened())
		Candidates.Add(ChestID, ChestActor);
	else Candidates.Remove(ChestID);
	UpdateTick();
}

void ULY_ChestGuideComponent::UpdateTick()
{
	const bool bHidden = GetFlowManager()->AreGuidesSuppressed();
	SetComponentTickEnabled(bStarted && !Candidates.IsEmpty() && !bHidden);
	if (bHidden && Guide) Guide->SetVisibility(ESlateVisibility::Collapsed);
	if (Candidates.IsEmpty()) HideMarker();
}

void ULY_ChestGuideComponent::HideMarker()
{
	TargetID = INDEX_NONE;
	Displayed.Reset();
	if (Guide)
	{
		Guide->ResetReveal();
		Guide->SetVisibility(ESlateVisibility::Collapsed);
	}
}

ALY_Chest* ULY_ChestGuideComponent::GetGuideTarget() const
{
	return Candidates.FindRef(TargetID).Get();
}

int32 ULY_ChestGuideComponent::ChooseTarget(const FVector& Origin) const
{
	double BestDistance = TNumericLimits<double>::Max();
	double CurrentDistance = BestDistance;
	int32 BestID = INDEX_NONE;
	for (const auto& Pair : Candidates)
	{
		const ALY_Chest* Chest = Pair.Value.Get();
		if (!Chest) continue;
		const double Distance = FVector::Distance(Origin, Chest->GetActorLocation());
		if (Pair.Key == TargetID) CurrentDistance = Distance;
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			BestID = Pair.Key;
		}
	}
	if (BestID != INDEX_NONE && (CurrentDistance <= BestDistance || CurrentDistance - BestDistance < SwitchBufferDistance))
		return TargetID;
	return BestID;
}

void ULY_ChestGuideComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
	Super::TickComponent(DeltaTime, TickType, TickFunction);
	const int32 PreviousCount = Candidates.Num();
	for (auto It = Candidates.CreateIterator(); It; ++It)
	{
		if (!It.Value().IsValid()) It.RemoveCurrent();
	}
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = PC && PC->IsLocalController() ? PC->GetPawn() : nullptr;
	const int32 PreviousID = TargetID;
	TargetID = Pawn ? ChooseTarget(Pawn->GetActorLocation()) : INDEX_NONE;
	if (TargetID != PreviousID || PreviousCount != Candidates.Num()) RefreshFlowDebug();
	ALY_Chest* Target = GetGuideTarget();
	if (!Target)
	{
		// 暂无角色时保留候选，等角色生成或重新受控。
		HideMarker();
		if (Candidates.IsEmpty()) SetComponentTickEnabled(false);
		return;
	}
	if (!Guide)
	{
		Guide = CreateWidget<ULY_ChestGuideWidget>(PC, GuideWidgetClass);
		if (!Guide) return;
		Guide->AddToViewport();
	}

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
	LY_GuideProjection::FMarker Marker;
	const FVector Point = Displayed->GetActorLocation() + FVector(0, 0, MarkerHeight);
	const bool bVisible = LY_GuideProjection::Project(*PC, Point, EdgePadding, Marker);
	if (bVisible) Guide->PlaceMarker(Marker.Offset, Marker.Direction, Marker.bOffscreen);
	Guide->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

FString ULY_ChestGuideComponent::GetDebugSummary() const
{
	const FString Target = GetGuideTarget() ? FString::Printf(TEXT("Chest_%02d"), TargetID) : TEXT("-");
	return FString::Printf(TEXT("Candidates %d  |  Target %s"), Candidates.Num(), *Target);
}

void ULY_ChestGuideComponent::ShutdownFlow()
{
	GetFlowManager()->OnGuideVisibilityChanged.RemoveAll(this);
	bStarted = false;
	SetComponentTickEnabled(false);
	if (IsValid(Chests)) Chests->OnChestStateChanged.RemoveDynamic(this, &ULY_ChestGuideComponent::HandleChestChanged);
	Chests = nullptr;
	Candidates.Reset();
	HideMarker();
	if (Guide) Guide->RemoveFromParent();
	Guide = nullptr;
}
