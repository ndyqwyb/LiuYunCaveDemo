#include "Mechanics/LY_RibbonLightPath.h"

#include "Components/BoxComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "TimerManager.h"

ALY_RibbonLightPath::ALY_RibbonLightPath()
{
	// 保留父类的通行开关，但直盒不再阻挡角色。
	WalkableCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	WalkableCollision->SetGenerateOverlapEvents(false);
	WalkableCollision->SetCanEverAffectNavigation(false);
	WalkableCollision->SetBoxExtent(FVector(1));
	Ribbon = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Ribbon"));
	Ribbon->SetupAttachment(SceneRoot);
	Ribbon->SetCollisionProfileName(TEXT("BlockAll"));
	Ribbon->SetCastShadow(false);
	Ribbon->bUseComplexAsSimpleCollision = true;
	Ribbon->SetGenerateOverlapEvents(false);
}

void ALY_RibbonLightPath::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	BuildRibbon();
	SetWipe(PreviewWipe);
	Ribbon->SetCollisionEnabled(bWalkableWhenShown && PreviewWipe >= 1.f
		? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
}

void ALY_RibbonLightPath::BuildRibbon()
{
	const double Run = EndOffset.Size2D();
	if (Run < 1.0 || EndOffset.ContainsNaN())
	{
		Ribbon->ClearAllMeshSections();
		return;
	}

	const FVector Side(-EndOffset.Y / Run, EndOffset.X / Run, 0);
	const double Grade = FMath::Abs(EndOffset.Z) / Run;
	// 两端等加速过渡，中间匀坡。为陡桥缩短过渡区，给拱高留出坡度余量。
	constexpr double SafeGrade = 0.90;
	const double Ease = FMath::Clamp<double>(EndEase, 0., 1.);
	const double Ramp = FMath::Clamp(1. - Grade / SafeGrade, 0., 0.34);
	const double PeakGrade = Grade * (1. - Ease + Ease / (1. - Ramp));
	const double MaxArch = FMath::Max(0., SafeGrade - PeakGrade) * Run / UE_DOUBLE_PI;
	const double Arch = FMath::Clamp<double>(ArchCm, -MaxArch, MaxArch);
	if (Grade > SafeGrade)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: light path grade %.2f exceeds 0.90. Increase horizontal span."), *GetName(), Grade);
	}

	const int32 Segments = FMath::Clamp(FMath::CeilToInt(EndOffset.Size() / 22.), 32, 512);
	TArray<FVector> Spine;
	TArray<double> Distance;
	for (int32 I = 0; I <= Segments; ++I)
	{
		const double T = double(I) / Segments;
		const double U = FMath::Min(T, 1. - T);
		const double H = (U < Ramp ? 0.5 * U * U / Ramp : U - 0.5 * Ramp) / (1. - Ramp);
		const double Rise = FMath::Lerp(T, T < 0.5 ? H : 1. - H, Ease);
		FVector P = EndOffset * T;
		P.Z = EndOffset.Z * Rise + Arch * FMath::Square(FMath::Sin(UE_DOUBLE_PI * T));
		Spine.Add(P);
		Distance.Add(I ? Distance.Last() + FVector::Distance(P, Spine[I - 1]) : 0.);
	}

	// UV0.x 是整桥擦除进度，UV1.x 按实际弧长计米。形状变化不拉伸纹样。
	TArray<FVector> Vertices, Normals;
	TArray<int32> Triangles;
	TArray<FVector2D> UV0, UV1;
	TArray<FProcMeshTangent> Tangents;
	for (int32 I = 0; I <= Segments; ++I)
	{
		const FVector Forward = (Spine[FMath::Min(I+1, Segments)] - Spine[FMath::Max(I-1, 0)]).GetSafeNormal();
		for (int32 J = 0; J < 2; ++J)
		{
			Vertices.Add(Spine[I] + Side * (WidthCm * (J - 0.5)));
			Normals.Add(FVector::CrossProduct(Forward, Side));
			Tangents.Emplace(Forward, false);
			UV0.Emplace(Distance[I] / Distance.Last(), J);
			UV1.Emplace(Distance[I] * 0.01, J);
		}
		if (I)
		{
			const int32 K = 2 * I;
			Triangles.Append({K-2, K-1, K, K, K-1, K+1});
		}
	}
	Ribbon->CreateMeshSection(0, Vertices, Triangles, Normals, UV0, UV1, {}, {}, {}, Tangents, true);
	ActiveMaterial = RibbonMaterial ? UMaterialInstanceDynamic::Create(RibbonMaterial, this) : nullptr;
	Ribbon->SetMaterial(0, ActiveMaterial);
}

void ALY_RibbonLightPath::BeginPlay()
{
	// 关卡内放置的 Actor 在打包运行时不会重新执行构造脚本。
	if (!ActiveMaterial)
	{
		BuildRibbon();
	}
	WalkableCollision->OnComponentCollisionSettingsChangedEvent.AddUniqueDynamic(this, &ALY_RibbonLightPath::SyncWalkable);
	OnGrowFinished.AddUniqueDynamic(this, &ALY_RibbonLightPath::FinishWipe);
	OnRetractFinished.AddUniqueDynamic(this, &ALY_RibbonLightPath::FinishWipe);
	Super::BeginPlay();
	SyncWalkable(WalkableCollision);
}

void ALY_RibbonLightPath::SyncWalkable(UPrimitiveComponent* ChangedComponent)
{
	Ribbon->SetCollisionEnabled(ChangedComponent->GetCollisionEnabled());
}

void ALY_RibbonLightPath::SetWipe(float Value)
{
	CurrentWipe = FMath::Clamp(Value, 0.f, 1.f);
	if (ActiveMaterial)
	{
		ActiveMaterial->SetScalarParameterValue(TEXT("Wipe"), CurrentWipe);
	}
	Ribbon->SetVisibility(CurrentWipe > 0.f);
}

void ALY_RibbonLightPath::AnimateWipe(float Target, float Duration)
{
	GetWorldTimerManager().ClearTimer(WipeTimer);
	StartWipe = CurrentWipe;
	EndWipe = Target;
	StartTime = GetWorld()->GetTimeSeconds();
	WipeDuration = Duration;
	if (Duration <= KINDA_SMALL_NUMBER || StartWipe == Target)
	{
		SetWipe(Target);
		return;
	}
	AdvanceWipe();
}

void ALY_RibbonLightPath::AdvanceWipe()
{
	const float T = FMath::Clamp(float((GetWorld()->GetTimeSeconds() - StartTime) / WipeDuration), 0.f, 1.f);
	SetWipe(FMath::Lerp(StartWipe, EndWipe, T));
	if (T < 1.f)
	{
		WipeTimer = GetWorldTimerManager().SetTimerForNextTick(this, &ALY_RibbonLightPath::AdvanceWipe);
	}
}

void ALY_RibbonLightPath::FinishWipe()
{
	GetWorldTimerManager().ClearTimer(WipeTimer);
	SetWipe(IsShownTarget() ? 1.f : 0.f);
}

void ALY_RibbonLightPath::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(WipeTimer);
	WalkableCollision->OnComponentCollisionSettingsChangedEvent.RemoveDynamic(this, &ALY_RibbonLightPath::SyncWalkable);
	OnGrowFinished.RemoveDynamic(this, &ALY_RibbonLightPath::FinishWipe);
	OnRetractFinished.RemoveDynamic(this, &ALY_RibbonLightPath::FinishWipe);
	Super::EndPlay(EndPlayReason);
}
