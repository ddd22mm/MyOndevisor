#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SoullikeCombatComponent.generated.h"

UENUM()
enum class ESoullikeAction : uint8 { Idle, Light, Heavy, Dodge, Heal, SwitchWeapon, Shoot, Hit, Dead };

DECLARE_MULTICAST_DELEGATE_OneParam(FSoullikeActionEvent, ESoullikeAction);

/** Owns action locks, commit timing and resources. Contains no Blueprint gameplay. */
UCLASS(ClassGroup=(Soullike))
class SOULLIKE_API USoullikeCombatComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    USoullikeCombatComponent();
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTick) override;

    UFUNCTION() bool Request(ESoullikeAction NewAction);
    UFUNCTION() void Advance(float DeltaTime);
    UFUNCTION() void ResetResources();
    float ReceiveHit(float Damage, bool bInGuardCone, bool bIgnoreGuard = false);
    void ApplyGrabHold(float Seconds);
    bool SpendSprintStamina(float Amount);
    float GetActionDuration() const { return Duration; }
    bool IsInvulnerable() const;
    bool IsIdle() const { return Action == ESoullikeAction::Idle; }
    void SetGuard(bool bValue) { bGuarding = bValue && IsIdle() && !bBowEquipped; }

    FSoullikeActionEvent OnActionStarted;
    FSoullikeActionEvent OnActionCommitted;
    FSoullikeActionEvent OnActionFinished;

    UPROPERTY(VisibleAnywhere, Category="Runtime") float Health = 100.f;
    UPROPERTY(VisibleAnywhere, Category="Runtime") float Stamina = 100.f;
    UPROPERTY(VisibleAnywhere, Category="Runtime") int32 Heals = 3;
    UPROPERTY(VisibleAnywhere, Category="Runtime") int32 Arrows = 12;
    UPROPERTY(VisibleAnywhere, Category="Runtime") bool bBowEquipped = false;
    UPROPERTY(VisibleAnywhere, Category="Runtime") bool bBowUnlocked = true;
    UPROPERTY(VisibleAnywhere, Category="Runtime") bool bGuarding = false;
    UPROPERTY(VisibleAnywhere, Category="Runtime") ESoullikeAction Action = ESoullikeAction::Idle;
    UPROPERTY(VisibleAnywhere, Category="Runtime") float Elapsed = 0.f;

private:
    void Start(ESoullikeAction NewAction, float Duration, float CommitTime, float Cost);
    float Duration = 0.f;
    float CommitAt = -1.f;
    float RegenDelay = 0.f;
    bool bCommitted = false;
};
