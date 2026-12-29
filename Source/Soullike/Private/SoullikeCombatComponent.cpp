#include "SoullikeCombatComponent.h"
#include "SoullikeDemoSettings.h"

USoullikeCombatComponent::USoullikeCombatComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void USoullikeCombatComponent::BeginPlay()
{
    Super::BeginPlay();
    ResetResources();
}

void USoullikeCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTick)
{
    Super::TickComponent(DeltaTime, TickType, ThisTick);
    Advance(DeltaTime);
}

void USoullikeCombatComponent::ResetResources()
{
    const auto* Settings = GetDefault<USoullikeDemoSettings>();
    Health = Settings->MaxHealth;
    Stamina = Settings->MaxStamina;
    Heals = Settings->HealCharges;
    Arrows = bBowUnlocked ? Settings->TestArrows : 0;
    bBowEquipped = false;
    bGuarding = false;
    Action = ESoullikeAction::Idle;
    Elapsed = Duration = RegenDelay = 0.f;
    CommitAt = -1.f;
    bCommitted = false;
}

void USoullikeCombatComponent::Start(ESoullikeAction NewAction, float NewDuration, float CommitTime, float Cost)
{
    Action = NewAction;
    Duration = NewDuration;
    CommitAt = CommitTime;
    Elapsed = 0.f;
    bCommitted = false;
    bGuarding = false;
    Stamina = FMath::Max(0.f, Stamina - Cost);
    RegenDelay = NewDuration + .75f;
    OnActionStarted.Broadcast(NewAction);
}

bool USoullikeCombatComponent::Request(ESoullikeAction NewAction)
{
    if (!IsIdle()) return false;
    switch (NewAction)
    {
    case ESoullikeAction::Light:
        if (bBowEquipped) return Request(ESoullikeAction::Shoot);
        if (Stamina < 15.f) return false;
        Start(NewAction, .60f, .28f, 15.f); return true;
    case ESoullikeAction::Heavy:
        if (bBowEquipped || Stamina < 28.f) return false;
        Start(NewAction, 1.10f, .60f, 28.f); return true;
    case ESoullikeAction::Dodge:
        if (Stamina < 20.f) return false;
        Start(NewAction, .60f, -1.f, 20.f); return true;
    case ESoullikeAction::Heal:
        if (Heals <= 0 || Health >= GetDefault<USoullikeDemoSettings>()->MaxHealth) return false;
        Start(NewAction, 1.20f, .80f, 0.f); return true;
    case ESoullikeAction::SwitchWeapon:
        if (!bBowUnlocked) return false;
        Start(NewAction, .45f, .30f, 0.f); return true;
    case ESoullikeAction::Shoot:
        if (!bBowEquipped || Arrows <= 0 || Stamina < 12.f) return false;
        Start(NewAction, 1.05f, .70f, 0.f); return true;
    default: return false;
    }
}

bool USoullikeCombatComponent::SpendSprintStamina(float Amount)
{
    if (!IsIdle() || !FMath::IsFinite(Amount) || Amount < 0.f || Stamina <= 0.f) return false;
    Stamina = FMath::Max(0.f,Stamina-Amount);
    RegenDelay = .75f;
    return Stamina > 0.f;
}

void USoullikeCombatComponent::Advance(float DeltaTime)
{
    if (!FMath::IsFinite(DeltaTime) || DeltaTime <= 0.f || Action == ESoullikeAction::Dead) return;
    Elapsed += DeltaTime;
    // Only the portion beyond the delay regenerates stamina, including a hitch across its boundary.
    const float RegenTime = FMath::Max(0.f, DeltaTime - FMath::Max(0.f, RegenDelay));
    RegenDelay = FMath::Max(0.f, RegenDelay - DeltaTime);
    Stamina = FMath::Min(GetDefault<USoullikeDemoSettings>()->MaxStamina, Stamina + RegenTime * (bGuarding ? 10.f : 25.f));

    if (!IsIdle() && !bCommitted && CommitAt >= 0.f && Elapsed >= CommitAt)
    {
        bCommitted = true;
        const ESoullikeAction CommittedAction = Action;
        if (Action == ESoullikeAction::Heal)
        {
            --Heals;
            const float Max = GetDefault<USoullikeDemoSettings>()->MaxHealth;
            Health = FMath::Min(Max, Health + Max * .40f);
        }
        else if (Action == ESoullikeAction::SwitchWeapon) bBowEquipped = !bBowEquipped;
        else if (Action == ESoullikeAction::Shoot)
        {
            if (Arrows <= 0 || Stamina < 12.f) return;
            --Arrows;
            Stamina -= 12.f;
            RegenDelay = Duration - Elapsed + .75f;
        }
        OnActionCommitted.Broadcast(CommittedAction);
    }
    if (!IsIdle() && Elapsed >= Duration)
    {
        const ESoullikeAction Finished = Action;
        Action = ESoullikeAction::Idle;
        OnActionFinished.Broadcast(Finished);
    }
}

bool USoullikeCombatComponent::IsInvulnerable() const
{
    return Action == ESoullikeAction::Dodge && Elapsed >= .05f && Elapsed < .35f;
}

float USoullikeCombatComponent::ReceiveHit(float Damage, bool bInGuardCone, bool bIgnoreGuard)
{
    if (Action == ESoullikeAction::Dead || IsInvulnerable() || !FMath::IsFinite(Damage) || Damage <= 0.f) return 0.f;
    const bool bBlocked = !bIgnoreGuard && bGuarding && IsIdle() && bInGuardCone;
    const float Applied = bBlocked ? Damage * .45f : Damage;
    Health = FMath::Max(0.f, Health - Applied);
    if (bBlocked)
    {
        Stamina = FMath::Max(0.f, Stamina - Damage * 1.25f);
        RegenDelay = .75f;
        if (Stamina <= 0.f) Start(ESoullikeAction::Hit, .9f, -1.f, 0.f);
    }
    else Start(ESoullikeAction::Hit, .35f, -1.f, 0.f);
    if (Health <= 0.f) Start(ESoullikeAction::Dead, 0.f, -1.f, 0.f);
    return Applied;
}

void USoullikeCombatComponent::ApplyGrabHold(float Seconds)
{
    if (Health > 0.f && Action == ESoullikeAction::Hit && FMath::IsFinite(Seconds) && Seconds > 0.f)
        Start(ESoullikeAction::Hit,Seconds,-1.f,0.f);
}
