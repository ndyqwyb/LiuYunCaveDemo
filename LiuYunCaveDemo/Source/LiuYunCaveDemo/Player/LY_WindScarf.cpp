#include "Player/LY_WindScarf.h"
#include "ChaosCloth/ChaosClothConfig.h"
#include "ChaosCloth/ChaosClothingSimulationInteractor.h"
#include "ClothingAsset.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"

void FLY_WindScarf::PrepareLocalMesh(USkeletalMeshComponent* Mesh) const
{
	const USkeletalMesh* Asset = Mesh ? Mesh->GetSkeletalMeshAsset() : nullptr;
	if (!Asset || ClothName.IsNone()) return;

	// AnimeAdventurer 的低细节网格没有围巾模拟，画质偏移会让近景也使用 LOD1。
	for (const auto* Clothing : Asset->GetMeshClothingAssets())
	{
		const auto* Cloth = Cast<UClothingAssetCommon>(Clothing);
		if (!Cloth || Cloth->GetFName() != ClothName) continue;
		if (Cloth->LodMap.IsValidIndex(0) && Cloth->LodMap[0] != INDEX_NONE &&
			(!Cloth->LodMap.IsValidIndex(1) || Cloth->LodMap[1] == INDEX_NONE))
		{
			Mesh->SetForcedLOD(1); // UE 的强制等级从 1 开始，1 对应 LOD0。
		}
		return;
	}
}

void FLY_WindScarf::Update(USkeletalMeshComponent* Mesh, bool bInWind, const FVector& Velocity, float DeltaSeconds)
{
	if ((!bInWind && Influence == 0.f) || !Mesh || ClothName.IsNone()) return;

	const float Duration = bInWind ? EnterSeconds : ExitSeconds;
	Influence = FMath::Clamp(Influence + (bInWind ? 1.f : -1.f) * DeltaSeconds / FMath::Max(.05f, Duration), 0.f, 1.f);
	const FVector Horizontal(Velocity.X, Velocity.Y, 0.);
	Drift = FMath::VInterpTo(Drift, Horizontal.GetClampedToMaxSize(300.), DeltaSeconds, 6.f);

	// Chaos 将命令排队至下次模拟。不可见或暂停时仅允许最后一次复原。
	if (Influence > 0.f && (!Mesh->CanSimulateClothing() || Mesh->IsClothingSimulationSuspended()
		|| Mesh->bDisableClothSimulation || !Mesh->WasRecentlyRendered())) return;
	auto* Sim = Mesh->GetClothingSimulationInteractor();
	auto* Asset = Mesh->GetSkeletalMeshAsset();
	if (!Sim || !Asset) return;
	for (const auto& Clothing : Asset->GetMeshClothingAssets())
	{
		auto* Cloth = Cast<UClothingAssetCommon>(Clothing.Get());
		if (!Cloth || Cloth->GetFName() != ClothName) continue;
		auto* Config = Cloth->GetClothConfig<UChaosClothConfig>();
		auto* Control = Cast<UChaosClothingInteractor>(Sim->GetClothingInteractor(Cloth->GetName()));
		if (!Control || !Config) return;
		const float Alpha = FMath::SmoothStep(0.f, 1.f, Influence);
		Control->SetDamping(FMath::Lerp(Config->DampingCoefficient, .10f, Alpha), Config->LocalDampingCoefficient);
		// 角色到顶会从 600 cm/s 立即停下。减弱布料继承的运动，避免冲过头顶。
		Control->SetVelocityScale(FMath::Lerp(Config->LinearVelocityScale, FVector(.22, .22, .06), Alpha),
			FMath::Lerp(Config->AngularVelocityScale, .18f, Alpha), Config->FictitiousAngularScale);
		if (Influence == 0.f)
		{
			Control->SetGravity(Config->GravityScale, Config->bUseGravityOverride, Config->Gravity);
			Drift = FVector::ZeroVector;
			return;
		}

		// 模型 +Y 向前，围巾垂在 -X 一侧。使用世界时间，让悬停与身体动画独立。
		const double T = Mesh->GetWorld()->GetTimeSeconds();
		const double Sway = FMath::Sin(2.41 * T);
		const double Ripple = FMath::Sin(8.55 * T + .52 * Sway);
		const FVector Local(-660. + WaveStrength * (145. * Sway + 85. * Ripple),
			-790. + WaveStrength * 115. * FMath::Sin(3.23 * T), 0.);
		FVector Force = Mesh->GetComponentQuat().RotateVector(Local) - Drift * .62;
		Force.Z = Lift + WaveStrength * (115. * FMath::Sin(2.07 * T + .7) + 370. * Ripple + 155. * FMath::Sin(11.7 * T));
		const FVector Rest = Config->bUseGravityOverride ? Config->Gravity
			: FVector(0., 0., Mesh->GetWorld()->GetGravityZ() * Config->GravityScale);
		Control->SetGravity(1.f, true, FMath::Lerp(Rest, Force, Alpha));
		return;
	}
}
