#include "Mechanics/LY_WindField.h"
#include "Components/BoxComponent.h"
#include "Components/SplineComponent.h"
#include "Mechanics/LY_Chest.h"
#include "NiagaraComponent.h"
#include "TimerManager.h"
#include "Components/CapsuleComponent.h"
#include "Player/LY_PlayerCharacter.h"

ALY_WindField::ALY_WindField()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	ColumnVisuals = CreateDefaultSubobject<USceneComponent>(TEXT("ColumnVisuals"));
	ColumnVisuals->SetupAttachment(RootComponent);
	ColumnVisuals->SetAbsolute(false, false, true);
	Volume = CreateDefaultSubobject<UBoxComponent>(TEXT("Volume"));
	Volume->SetupAttachment(RootComponent);
	Volume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Volume->SetCollisionResponseToAllChannels(ECR_Ignore);
	Volume->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Volume->SetGenerateOverlapEvents(true);
	Volume->SetVisibility(false);
	Volume->SetAbsolute(false, true, true);
#if WITH_EDITORONLY_DATA
	Preview = CreateEditorOnlyDefaultSubobject<USplineComponent>(TEXT("CylinderPreview"));
	if (Preview)
	{
		Preview->SetupAttachment(RootComponent);
		Preview->SetAbsolute(false, true, true);
		Preview->SetHiddenInGame(true);
		Preview->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
#endif
}

void ALY_WindField::UpdateVisualScale()
{
	const float VisualHeight = ColumnHeight + FMath::Max(0.f, VisualTopExtension);
	ColumnVisuals->SetWorldScale3D(FVector(FieldRadius / 100.f, FieldRadius / 100.f, VisualHeight / 100.f));
}

void ALY_WindField::PostRegisterAllComponents()
{
	Super::PostRegisterAllComponents();
	// 已经放入关卡的实例加载时可能保留旧的组件缩放。
	UpdateVisualScale();
}

void ALY_WindField::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateVisualScale();
	// Broad phase only. The cylinder stays vertical and dimensions are in world units.
	Volume->SetWorldLocation(GetActorLocation() + FVector(0, 0, (ColumnHeight - BottomMargin) * .5));
	Volume->SetBoxExtent(FVector(FieldRadius + ExitMargin, FieldRadius + ExitMargin,
		(ColumnHeight + BottomMargin) * .5));
#if WITH_EDITORONLY_DATA
	if (Preview)
	{
		Preview->ClearSplinePoints(false);
		for (int Layer = 0; Layer < 2; ++Layer)
		{
			for (int i = 0; i <= 48; ++i)
			{
				const double Angle = i * UE_TWO_PI / 48;
				Preview->AddSplinePoint(FVector(FieldRadius * FMath::Cos(Angle),
					FieldRadius * FMath::Sin(Angle), Layer * ColumnHeight), ESplineCoordinateSpace::Local, false);
				Preview->SetSplinePointType(Layer * 49 + i, ESplinePointType::Linear, false);
			}
		}
		Preview->UpdateSpline();
	}
#endif
}

double ALY_WindField::GetCeilingWorldZ() const
{
	return GetActorLocation().Z + ColumnHeight;
}

bool ALY_WindField::ContainsCenter(const FVector& Center, bool bAlreadyInside) const
{
	const FVector Offset = Center - GetActorLocation();
	const double Radius = FieldRadius + (bAlreadyInside ? ExitMargin : 0.f);
	return Offset.SizeSquared2D() <= Radius * Radius && Offset.Z >= -BottomMargin
		&& Offset.Z <= ColumnHeight + (bAlreadyInside ? CeilingTolerance : 0.f);
}

void ALY_WindField::SetActivationAlpha(float Alpha)
{
	ActivationAlpha = Alpha;
	// 四个风场材质的 CPD[0] 是 WindFadeOut。默认 0 使编辑器预览始终完整可见。
	TInlineComponentArray<UPrimitiveComponent*> Parts(this);
	for (auto* Part : Parts)
		if (Part->IsAttachedTo(ColumnVisuals))
			Part->SetCustomPrimitiveDataFloat(0, 1.f - Alpha);
}

void ALY_WindField::UpdateFade()
{
	const float T = ActivationFadeDuration > 0.f
		? FMath::Clamp(float((GetWorld()->GetTimeSeconds() - FadeStartTime) / ActivationFadeDuration), 0.f, 1.f)
		: 1.f;
	SetActivationAlpha(FMath::SmoothStep(0.f, 1.f, T));
	if (T < 1.f)
		FadeTimer = GetWorldTimerManager().SetTimerForNextTick(this, &ALY_WindField::UpdateFade);
}

void ALY_WindField::UpdateWindEffects(bool bFadeIn)
{
	GetWorldTimerManager().ClearTimer(FadeTimer);
	if (bIsActive && bFadeIn)
	{
		FadeStartTime = GetWorld()->GetTimeSeconds();
		UpdateFade();
	}
	else SetActivationAlpha(bIsActive ? 1.f : 0.f);
	ColumnVisuals->SetHiddenInGame(!bIsActive, true);
	TInlineComponentArray<UNiagaraComponent*> Effects(this);
	for (UNiagaraComponent* FX : Effects)
	{
		if (!FX->IsAttachedTo(ColumnVisuals)) continue;
		if (bIsActive) FX->Activate(true);
		else FX->DeactivateImmediate();
	}
}

#if WITH_EDITOR
void ALY_WindField::ReplayWindFade()
{
	if (GetWorld() && GetWorld()->WorldType == EWorldType::PIE && bIsActive)
		UpdateWindEffects(true);
}
#endif

void ALY_WindField::BeginPlay()
{
	Super::BeginPlay();
	Volume->OnComponentBeginOverlap.AddDynamic(this, &ALY_WindField::HandleEnter);
	Volume->OnComponentEndOverlap.AddDynamic(this, &ALY_WindField::HandleExit);
	// 宝箱启动时不会广播 OnChestOpened；监听底层状态变化也能收到稍后初始化的已开箱。
	for (int32 Index = 0; Index < RequiredChests.Num(); ++Index)
	{
		ALY_Chest* Chest = RequiredChests[Index];
		if (!IsValid(Chest))
		{
			UE_LOG(LogTemp, Warning, TEXT("%s: RequiredChests[%d] is empty. Assign a chest or remove this entry."), *GetName(), Index);
			continue;
		}
		Chest->OnMechanicStateChanged.AddUniqueDynamic(this, &ALY_WindField::HandleChestState);
	}
	if (AreRequiredChestsOpened()) ApplyFieldState(true, false);
	else UpdateWindEffects(false);
}

bool ALY_WindField::AreRequiredChestsOpened() const
{
	for (const ALY_Chest* Chest : RequiredChests)
	{
		if (!IsValid(Chest) || !Chest->IsOpened()) return false;
	}
	return true;
}

void ALY_WindField::HandleChestState(ALY_MechanicBase* Mechanic, ELY_MechanicState NewState)
{
	// 宝箱 BeginPlay 恢复的 Completed 也属于开局已激活。
	if (NewState == ELY_MechanicState::Completed) ApplyFieldState(true, Mechanic->HasActorBegunPlay());
}

void ALY_WindField::EndPlay(const EEndPlayReason::Type Reason)
{
	GetWorldTimerManager().ClearTimer(FadeTimer);
	for (ALY_Chest* Chest : RequiredChests)
	{
		if (IsValid(Chest))
			Chest->OnMechanicStateChanged.RemoveDynamic(this, &ALY_WindField::HandleChestState);
	}
	bIsActive = false;
	RefreshOccupants();
	Super::EndPlay(Reason);
}

void ALY_WindField::SetFieldActive(bool bNewActive)
{
	ApplyFieldState(bNewActive, HasActorBegunPlay());
}

void ALY_WindField::ApplyFieldState(bool bNewActive, bool bFadeIn)
{
	if (bIsActive == bNewActive || (bNewActive && !AreRequiredChestsOpened())) return;
	bIsActive = bNewActive;
	UpdateWindEffects(bFadeIn);
	RefreshOccupants();
	OnWindStateChanged.Broadcast(bIsActive);
}

void ALY_WindField::RefreshOccupants()
{
	TArray<AActor*> Players;
	Volume->GetOverlappingActors(Players, ALY_PlayerCharacter::StaticClass());
	for (AActor* Actor : Players)
	{
		auto* Player = CastChecked<ALY_PlayerCharacter>(Actor);
		if (bIsActive && Volume->IsOverlappingComponent(Player->GetCapsuleComponent()))
			Player->TrackWindField(this);
		else
			Player->UntrackWindField(this);
	}
}

void ALY_WindField::HandleEnter(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent* OtherComp,
	int32, bool, const FHitResult&)
{
	auto* Player = Cast<ALY_PlayerCharacter>(Other);
	if (bIsActive && Player && OtherComp == Player->GetCapsuleComponent())
		Player->TrackWindField(this);
}

void ALY_WindField::HandleExit(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent* OtherComp, int32)
{
	auto* Player = Cast<ALY_PlayerCharacter>(Other);
	if (Player && OtherComp == Player->GetCapsuleComponent())
		Player->UntrackWindField(this);
}
