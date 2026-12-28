// LY_PlayerCharacter.cpp

#include "Player/LY_PlayerCharacter.h"
#include "GameFlow/LY_RespawnComponent.h"
#include "Mechanics/LY_WindField.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Player/LY_InteractComponent.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "Player/LY_InteractOptions.h"
#include "UObject/ConstructorHelpers.h"

ALY_PlayerCharacter::ALY_PlayerCharacter()
{
	// 交互组件：默认子对象，挂在玩家身上，随角色一起生成 / 销毁。
	// 相机不用手动指定 —— 组件会在 BeginPlay 自动找角色身上的 CameraComponent。
	InteractComponent = CreateDefaultSubobject<ULY_InteractComponent>(TEXT("InteractComponent"));

	static ConstructorHelpers::FClassFinder<ULY_InteractOptions> Menu(TEXT("/Game/UI/HUD/WBP_LY_InteractOptions"));
	OptionsWidgetClass = Menu.Class;
	ApplyLYTuning();
}

void ALY_PlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	OnCharacterMovementUpdated.AddDynamic(this, &ALY_PlayerCharacter::UpdateWindMovement);
	InteractComponent->OnInteractOptionsChanged.AddUniqueDynamic(this, &ALY_PlayerCharacter::ShowInteractOptions);
	InteractComponent->OnInteractPerformed.AddUniqueDynamic(this, &ALY_PlayerCharacter::OnOptionPerformed);

	// 蓝图里改过的数值也在开游戏时应用一次，保证编辑器预览与实际手感一致。
	ApplyLYTuning();
}

void ALY_PlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// 继续使用本地角色的输入上下文。
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	WindScarf.PrepareLocalMesh(GetMesh());
	PlayerInputComponent->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &ALY_PlayerCharacter::SelectPreviousOption).bConsumeInput = false;
	PlayerInputComponent->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &ALY_PlayerCharacter::SelectNextOption).bConsumeInput = false;

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (RunAction)
		{
			EnhancedInputComponent->BindAction(RunAction, ETriggerEvent::Started, this, &ALY_PlayerCharacter::StartRunning);
			EnhancedInputComponent->BindAction(RunAction, ETriggerEvent::Completed, this, &ALY_PlayerCharacter::StopRunning);
			EnhancedInputComponent->BindAction(RunAction, ETriggerEvent::Canceled, this, &ALY_PlayerCharacter::StopRunning);
		}
		// InteractAction 是蓝图上指定的资产；没指定就不绑，不报错。
		if (InteractAction)
		{
			EnhancedInputComponent->BindAction(
				InteractAction,
				ETriggerEvent::Started,
				this,
				&ALY_PlayerCharacter::OnInteractPressed);
		}
	}
}

void ALY_PlayerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	InteractComponent->OnInteractOptionsChanged.RemoveDynamic(this, &ALY_PlayerCharacter::ShowInteractOptions);
	InteractComponent->OnInteractPerformed.RemoveDynamic(this, &ALY_PlayerCharacter::OnOptionPerformed);
	if (OptionsWidget)
	{
		OptionsWidget->RemoveFromParent();
		OptionsWidget = nullptr;
	}
	ExitWindField(WindField);
	Super::EndPlay(EndPlayReason);
}

void ALY_PlayerCharacter::SelectPreviousOption()
{
	InteractComponent->CycleOption(-1);
}

void ALY_PlayerCharacter::SelectNextOption()
{
	InteractComponent->CycleOption(1);
}

void ALY_PlayerCharacter::OnInteractPressed()
{
	// 只负责「扣扳机」：当前有没有目标、能不能交互，全由组件判断。
	if (InteractComponent)
	{
		InteractComponent->TryInteract();
	}
}

void ALY_PlayerCharacter::UnPossessed()
{
	StopRunning();
	Super::UnPossessed();
}

void ALY_PlayerCharacter::StartRunning()
{
	bRunHeld = true;
	RefreshMoveSpeed();
}

void ALY_PlayerCharacter::StopRunning()
{
	bRunHeld = false;
	RefreshMoveSpeed();
}

void ALY_PlayerCharacter::RefreshMoveSpeed()
{
	const float Speed = bRunHeld ? LYMaxRunSpeed : LYMaxWalkSpeed;
	if (bIsInWindField)
	{
		// 上升时只更新离场目标速度，保持风场限速。
		SavedWalkSpeed = Speed;
		if (!bIsWindHovering) return;
	}
	GetCharacterMovement()->MaxWalkSpeed = Speed;
}

void ALY_PlayerCharacter::ApplyLYTuning()
{
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		RefreshMoveSpeed();
		if (bIsInWindField)
		{
			SavedAirControl = LYAirControl;
		}
		else
		{
			Movement->AirControl = LYAirControl;
		}
		Movement->JumpZVelocity = LYJumpZVelocity;
		Movement->BrakingDecelerationWalking = LYBrakingDecelerationWalking;
	}

	if (USpringArmComponent* Boom = GetCameraBoom())
	{
		Boom->TargetArmLength = LYCameraArmLength;
		Boom->SocketOffset = LYCameraSocketOffset;
		Boom->bDoCollisionTest = bLYCameraCollisionTest;
	}
}

void ALY_PlayerCharacter::ShowInteractOptions(const TArray<FText>& Options, int32 SelectedIndex)
{
	const bool bShow = Options.IsValidIndex(SelectedIndex);
	if (bShow && !OptionsWidget && OptionsWidgetClass && IsLocallyControlled())
	{
		OptionsWidget = CreateWidget<ULY_InteractOptions>(Cast<APlayerController>(GetController()), OptionsWidgetClass);
		if (OptionsWidget)
		{
			OptionsWidget->AddToViewport();
		}
	}
	if (!OptionsWidget) return;

	// 原玩家蓝图继续管理单行提示。多选和随后失焦期间，隔离其 FadeIn / FadeOut。
	if (!PrimaryPrompt)
	{
		const auto* Property = FindFProperty<FObjectPropertyBase>(GetClass(), TEXT("InteractPrompt"));
		PrimaryPrompt = Property ? Cast<UUserWidget>(Property->GetObjectPropertyValue_InContainer(this)) : nullptr;
	}
	if (PrimaryPrompt)
	{
		if (auto* Root = PrimaryPrompt->GetWidgetFromName(TEXT("PromptRoot")))
		{
			if (bShow)
			{
				Root->SetVisibility(ESlateVisibility::Collapsed);
			}
			else if (InteractComponent->HasInteractTarget())
			{
				Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			}
		}
	}
	if (bShow)
	{
		OptionsWidget->SetOptions(Options, SelectedIndex);
	}
	else
	{
		OptionsWidget->HideOptions(InteractComponent->HasInteractTarget());
	}
}

void ALY_PlayerCharacter::OnOptionPerformed(AActor* Target)
{
	if (OptionsWidget && Target == InteractComponent->GetCurrentInteractTarget()
		&& !InteractComponent->InteractOptions.IsEmpty())
	{
		OptionsWidget->ConfirmSelection();
	}
}

void ALY_PlayerCharacter::Jump()
{
	if (!bGameplaySuspended && !bIsInWindField) Super::Jump();
}

// A box overlap only registers a candidate. Crossing its corners never lifts the player.
void ALY_PlayerCharacter::TrackWindField(ALY_WindField* Field)
{
	NearbyFields.AddUnique(Field);
	if (!bIsInWindField && Field->ContainsCenter(GetActorLocation(), false))
		EnterWindField(Field);
}

void ALY_PlayerCharacter::UntrackWindField(ALY_WindField* Field)
{
	NearbyFields.Remove(Field);
	ExitWindField(Field);
}

ALY_WindField* ALY_PlayerCharacter::GetCurrentWindField() const
{
	return IsValid(WindField) && WindField->bIsActive ? WindField.Get() : nullptr;
}

void ALY_PlayerCharacter::EnterWindField(ALY_WindField* Field)
{
	if (bGameplaySuspended || !IsValid(Field) || !Field->bIsActive || WindField == Field) return;
	ExitWindField(WindField);
	WindField = Field;
	bIsInWindField = true;
	InteractComponent->SetWindSuppressed(true);
	StopJumping();

	auto* Move = GetCharacterMovement();
	SavedWalkSpeed = Move->MaxWalkSpeed;
	SavedTurnRate = Move->RotationRate.Yaw;
	Move->RotationRate.Yaw = WindTurnRate;
	SavedGravity = Move->GravityScale;
	SavedAirControl = Move->AirControl;
	SavedBraking = Move->BrakingDecelerationFalling;
	Move->GravityScale = 0.f;
	Move->AirControl = 1.f;
	Move->BrakingDecelerationFalling = 1200.f;
	Move->SetMovementMode(MOVE_Falling);
	// 限制入柱下冲，避免高速坠落时穿过底面。
	EntryVelocityZ = FMath::Clamp<float>(Move->Velocity.Z, -Field->RiseSpeed, Field->RiseSpeed);
	WindTime = 0.f;
	ApplyWindVelocity(0.f);
	OnEnteredWindField.Broadcast(Field);
}

void ALY_PlayerCharacter::ExitWindField(ALY_WindField* Field)
{
	if (!bIsInWindField || WindField != Field) return;
	auto* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = SavedWalkSpeed;
	Move->RotationRate.Yaw = SavedTurnRate;
	Move->GravityScale = SavedGravity;
	Move->AirControl = SavedAirControl;
	Move->BrakingDecelerationFalling = SavedBraking;
	Move->Velocity.Z = FMath::Min(0.0, Move->Velocity.Z);
	WindField = nullptr;
	bIsInWindField = false;
	InteractComponent->SetWindSuppressed(false);
	bIsWindHovering = false;
}

// 跟随角色移动组件的实际更新，避免依赖两个 Actor 的 Tick 顺序。
void ALY_PlayerCharacter::UpdateWindMovement(float DeltaSeconds, FVector, FVector)
{
	if (bGameplaySuspended) return;
	WindScarf.Update(GetMesh(), bIsInWindField, GetVelocity(), DeltaSeconds);
	if (bIsInWindField)
	{
		if (IsValid(WindField) && WindField->bIsActive && WindField->ContainsCenter(GetActorLocation(), true))
		{
			ApplyWindVelocity(DeltaSeconds);
			return;
		}
		ExitWindField(WindField);
	}
	for (const auto& WeakField : NearbyFields)
	{
		ALY_WindField* Field = WeakField.Get();
		if (Field && Field->bIsActive && Field->ContainsCenter(GetActorLocation(), false))
		{
			EnterWindField(Field);
			return;
		}
	}
}

void ALY_PlayerCharacter::ApplyWindVelocity(float DeltaSeconds)
{

	auto* Move = GetCharacterMovement();
	if (Move->IsMovingOnGround()) Move->SetMovementMode(MOVE_Falling);
	const double Remaining = WindField->GetCeilingWorldZ() - GetActorLocation().Z;
	const float Tolerance = WindField->CeilingTolerance;
	bIsWindHovering = Remaining <= (bIsWindHovering ? 2.f * Tolerance : Tolerance);
	Move->MaxWalkSpeed = bIsWindHovering ? SavedWalkSpeed :
		FMath::Min(SavedWalkSpeed, WindField->RisingHorizontalSpeed);
	Move->Velocity = Move->Velocity.GetClampedToMaxSize2D(Move->MaxWalkSpeed);
	WindTime += DeltaSeconds;
	const float Speed = FMath::Lerp(EntryVelocityZ, WindField->RiseSpeed, WindField->EntryBlendTime > 0.f ?
		FMath::Min(WindTime / WindField->EntryBlendTime, 1.f) : 1.f);
	Move->Velocity.Z = bIsWindHovering ? 0.f : Speed;
}

void ALY_PlayerCharacter::FellOutOfWorld(const UDamageType& DamageType)
{
	if (bGameplaySuspended) return;
	if (auto* Respawn = ULY_RespawnComponent::Find(this))
		if (Respawn->RequestRespawn(this)) return;
	Super::FellOutOfWorld(DamageType);
}

void ALY_PlayerCharacter::SuspendGameplay()
{
	bGameplaySuspended = true;
	ExitWindField(WindField);
	InteractComponent->SetGameplaySuppressed(true);
	StopJumping();
	StopRunning();
	ConsumeMovementInputVector();
	auto* Move = GetCharacterMovement();
	Move->StopMovementImmediately();
	Move->ClearAccumulatedForces();
	Move->DisableMovement();
	SetBase(nullptr);
}

void ALY_PlayerCharacter::ResumeGameplay()
{
	auto* Move = GetCharacterMovement();
	ConsumeMovementInputVector();
	Move->StopMovementImmediately();
	Move->SetMovementMode(MOVE_Walking);
	InteractComponent->SetGameplaySuppressed(false);
	bGameplaySuspended = false;
}
