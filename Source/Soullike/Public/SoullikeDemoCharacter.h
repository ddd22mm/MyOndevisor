#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SoullikeCombatComponent.h"
#include "SoullikeCharacterPresentation.h"
#include "SoullikeDemoCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UChildActorComponent;
class UAnimSequence;
class ASoullikeDogBoss;

UCLASS()
class SOULLIKE_API ASoullikeDemoCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    ASoullikeDemoCharacter();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual void Jump() override;
    virtual void Landed(const FHitResult& Hit) override;
    virtual float TakeDamage(float Damage, const FDamageEvent& Event, AController* Instigator, AActor* Causer) override;
    UFUNCTION() void Rest();
    void SetCheckpoint(const FVector& Location) { SpawnLocation = Location; }
    void ReleaseHeldInputs();
    UPROPERTY(VisibleAnywhere) TObjectPtr<USoullikeCombatComponent> Combat;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USpringArmComponent> SpringArm;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UChildActorComponent> Sword;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UChildActorComponent> Bow;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USoullikePresentationComponent> Presentation;
private:
    void Light();
    void Heavy();
    void Dodge();
    void DodgeSprintPressed();
    void DodgeSprintReleased();
    void SelectPrimaryWeapon();
    void SelectSecondaryWeapon();
    void ScrollUp();
    void ScrollDown();
    bool IsShiftHeld() const;
    bool HasActiveCombat() const;
    FVector GetDesiredMoveDirection() const;
    void Heal();
    void SwitchWeapon();
    void GuardOn();
    void GuardOff();
    void ToggleLockOn();
    void Interact();
    void ActionStarted(ESoullikeAction Action);
    void ActionCommitted(ESoullikeAction Action);
    void ActionFinished(ESoullikeAction Action);
    void PlayMotion(ESoullikeMotion Motion, UAnimSequence* Clip, bool bLoop = false, float Duration = 0.f);
    void UpdateWeaponVisuals();
    UPROPERTY() TObjectPtr<UAnimSequence> IdleClip;
    UPROPERTY() TObjectPtr<UAnimSequence> WalkClip;
    UPROPERTY() TObjectPtr<UAnimSequence> JumpClip;
    UPROPERTY() TObjectPtr<UAnimSequence> LightClip;
    UPROPERTY() TObjectPtr<UAnimSequence> HeavyClip;
    UPROPERTY() TObjectPtr<UAnimSequence> HitClip;
    UPROPERTY() TObjectPtr<UAnimSequence> DeathClip;
    UPROPERTY() TObjectPtr<UAnimSequence> BowClip;
    FVector DodgeDirection;
    FVector SpawnLocation;
    bool bWalking = false;
    bool bGuardHeld = false;
    bool bGuardVisual = false;
    bool bDodgeSprintHeld = false;
    bool bSprinting = false;
    bool bBackstepping = false;
    float DodgeSprintHeldSeconds = 0.f;
    UPROPERTY(Transient) TObjectPtr<ASoullikeDogBoss> LockTarget;
};
