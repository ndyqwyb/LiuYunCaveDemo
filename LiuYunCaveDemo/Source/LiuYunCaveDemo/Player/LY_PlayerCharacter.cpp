// LY_PlayerCharacter.cpp

#include "Player/LY_PlayerCharacter.h"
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
	InteractComponent->OnInteractOptionsChanged.AddUniqueDynamic(this, &ALY_PlayerCharacter::ShowInteractOptions);
	InteractComponent->OnInteractPerformed.AddUniqueDynamic(this, &ALY_PlayerCharacter::OnOptionPerformed);

	// 蓝图里改过的数值也在开游戏时应用一次，保证编辑器预览与实际手感一致。
	ApplyLYTuning();
}

void ALY_PlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// 父类先绑移动 / 跳跃 / 镜头，这里再补交互，互不覆盖。
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	PlayerInputComponent->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &ALY_PlayerCharacter::SelectPreviousOption).bConsumeInput = false;
	PlayerInputComponent->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &ALY_PlayerCharacter::SelectNextOption).bConsumeInput = false;

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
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

void ALY_PlayerCharacter::ApplyLYTuning()
{
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = LYMaxWalkSpeed;
		Movement->JumpZVelocity = LYJumpZVelocity;
		Movement->AirControl = LYAirControl;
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
