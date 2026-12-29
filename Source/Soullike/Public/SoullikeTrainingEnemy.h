#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SoullikeTrainingEnemy.generated.h"
class UAnimSequence;
class UChildActorComponent;

/** Native melee opponent. Display-only child actors reuse the previous placeholder art. */
UCLASS()
class SOULLIKE_API ASoullikeTrainingEnemy : public ACharacter
{
    GENERATED_BODY()
public:
    ASoullikeTrainingEnemy();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual float TakeDamage(float Damage, const FDamageEvent& Event, AController* Instigator, AActor* Causer) override;
    UFUNCTION() void ResetEnemy();
    UPROPERTY(VisibleAnywhere) float Health = 100.f;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UChildActorComponent> Club;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UChildActorComponent> Mask;
private:
    void Strike();
    void PlayClip(UAnimSequence* Clip, bool bLoop = false);
    UPROPERTY() TObjectPtr<UAnimSequence> IdleClip;
    UPROPERTY() TObjectPtr<UAnimSequence> WalkClip;
    UPROPERTY() TObjectPtr<UAnimSequence> AttackClip;
    UPROPERTY() TObjectPtr<UAnimSequence> HitClip;
    UPROPERTY() TObjectPtr<UAnimSequence> DeathClip;
    FVector Home;
    float AttackTime = -1.f;
    float Stagger = 0.f;
    float Cooldown = 0.f;
    int32 Hits = 0;
    bool bWalking = false;
    bool bSecondSwing = false;
};
