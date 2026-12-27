#include "Player/LY_PlayerAnimInstance.h"
#include "Player/LY_PlayerCharacter.h"

void ULY_PlayerAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	const auto* Player = Cast<ALY_PlayerCharacter>(TryGetPawnOwner());
	FVector2D Target = FVector2D::ZeroVector;
	if (Player && Player->bIsInWindField)
	{
		// 角色逐渐转向输入方向，侧压自然过渡到前压。忽略风场的垂直速度。
		const FVector Input = Player->GetLastMovementInputVector().GetClampedToMaxSize2D(1.);
		const FVector Local = Player->GetActorQuat().UnrotateVector(Input);
		Target = FVector2D(Local.X, Local.Y);
	}
	else if (Lean.IsZero())
	{
		return;
	}

	// 约在指定时长内完成 95% 的变化，松手比按下更缓和。
	const float Seconds = Target.IsNearlyZero() ? RecoverSeconds : LeanInSeconds;
	Lean += (Target - Lean) * (1. - FMath::Exp(-3.f * DeltaSeconds / FMath::Max(.01f, Seconds)));
	if (Lean.IsNearlyZero(.001)) Lean = FVector2D::ZeroVector;

	// 模型局部 +Y 朝前，-X 朝右。沿同一轴分摊旋转，头部反向补偿。
	const double Forward = Lean.X * (Lean.X >= 0. ? ForwardLean : BackwardLean);
	const FVector Axis = FVector(-Forward, -Lean.Y * SideLean, 0.);
	const double Angle = FMath::DegreesToRadians(Axis.Size());
	const FVector Unit = Axis.GetSafeNormal();
	WindPelvis = FQuat(Unit, Angle * .56).Rotator();
	WindSpine = FQuat(Unit, Angle * .29).Rotator();
	WindShoulders = FQuat(Unit, Angle * .15).Rotator();
	WindHead = FQuat(Unit, Angle * -.38).Rotator();
}
