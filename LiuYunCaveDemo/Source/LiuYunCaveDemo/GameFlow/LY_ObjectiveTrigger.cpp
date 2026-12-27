#include "GameFlow/LY_ObjectiveTrigger.h"
#include "CollisionShape.h"
#include "Components/BillboardComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Character.h"
#include "UObject/ConstructorHelpers.h"

ALY_ObjectiveTrigger::ALY_ObjectiveTrigger()
{
	PrimaryActorTick.bCanEverTick = false;
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	SetRootComponent(Box);
	Box->InitBoxExtent(FVector(150, 150, 80));
	Box->ShapeColor = FColor(255, 193, 48);
	Box->SetCanEverAffectNavigation(false);
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Box->SetGenerateOverlapEvents(false);
	Box->SetHiddenInGame(true);
#if WITH_EDITORONLY_DATA
	if (auto* Icon = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("TriggerIcon")))
	{
		Icon->SetupAttachment(Box);
		Icon->SetAbsolute(false, false, true);
		Icon->SetHiddenInGame(true);
		static ConstructorHelpers::FObjectFinderOptional<UTexture2D> Sprite(TEXT("/Engine/EditorResources/S_TriggerBox.S_TriggerBox"));
		Icon->SetSprite(Sprite.Get());
	}
#endif
}

bool ALY_ObjectiveTrigger::ContainsPlayer(const APawn* Pawn) const
{
	const ACharacter* Player = Cast<ACharacter>(Pawn);
	if (!IsValid(Player)) return false;
	const UCapsuleComponent* Capsule = Player->GetCapsuleComponent();
	// 激活前盒子关闭，没有缓存重叠记录。只针对当前玩家的胶囊即时查询一次。
	return IsValid(Capsule) && Capsule->OverlapComponent(
		Box->GetComponentLocation(), Box->GetComponentQuat(), Box->GetCollisionShape());
}

void ALY_ObjectiveTrigger::SetListening(bool bEnabled)
{
	Box->SetHiddenInGame(!bEnabled || !bShowTriggerDebug);
	Box->SetGenerateOverlapEvents(bEnabled);
	// 重新启用碰撞可能同步触发 BeginOverlap 并结束当前任务。
	Box->SetCollisionEnabled(bEnabled ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

#if WITH_EDITOR
void ALY_ObjectiveTrigger::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
	Super::PostEditChangeProperty(Event);
	if (Event.GetPropertyName() == GET_MEMBER_NAME_CHECKED(ALY_ObjectiveTrigger, bShowTriggerDebug))
		Box->SetHiddenInGame(!bShowTriggerDebug || !Box->IsQueryCollisionEnabled());
}
#endif
