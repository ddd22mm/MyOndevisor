#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SoullikeDogBoss.generated.h"

class ASoullikeDemoCharacter;
class USoullikePresentationComponent;
class UStaticMeshComponent;
class UAnimSequence;

UENUM()
enum class ESoullikeDogPattern : uint8 { PawScratch2Hit, ShortPounceBite, WarningBarkPush, BloodScentTrack, BiteAndShakeGrab };
UENUM()
enum class ESoullikeBossState : uint8 { Waiting, Chasing, Telegraph, Attacking, Recovery, Defeated };

/** Provisional timings, based on the Dog row in Current/Data/DT_BossPatternsPhases.csv. */
struct SOULLIKE_API FSoullikeDogAttack
{
    float Warning, Active, Recovery, Range, Damage, SecondHit, TravelSpeed;
    bool bGrab;
    static FSoullikeDogAttack For(ESoullikeDogPattern Pattern);
    static constexpr float DamageMultiplier = .75f;
    static constexpr float RecoveryMultiplier = 1.15f;
};

/** Five-pattern native boss. No rig, animation notify or Blueprint owns damage. */
UCLASS()
class SOULLIKE_API ASoullikeDogBoss : public ACharacter
{
    GENERATED_BODY()
public:
    ASoullikeDogBoss();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual float TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer) override;
    UFUNCTION() void ResetEncounter();
    UFUNCTION() void StartEncounter(ASoullikeDemoCharacter* Player);
    UFUNCTION() void AdvanceEncounter(float DeltaTime);
    UFUNCTION() bool StartPattern(ESoullikeDogPattern NewPattern);
    bool IsEngaged() const { return State != ESoullikeBossState::Waiting && State != ESoullikeBossState::Defeated; }
    bool IsDefeated() const { return State == ESoullikeBossState::Defeated; }
    const TCHAR* GetPatternLabel() const;
    UPROPERTY(VisibleAnywhere, Category="Boss") float Health = 1200.f;
    UPROPERTY(EditAnywhere, Category="Boss", meta=(ClampMin="1")) float MaxHealth = 1200.f;
    UPROPERTY(VisibleAnywhere, Category="Boss") ESoullikeBossState State = ESoullikeBossState::Waiting;
    UPROPERTY(VisibleAnywhere, Category="Boss") ESoullikeDogPattern Pattern = ESoullikeDogPattern::PawScratch2Hit;
    UPROPERTY(VisibleAnywhere, Category="Boss") float StateTime = 0.f;
    UPROPERTY(VisibleAnywhere, Category="Presentation") TObjectPtr<USoullikePresentationComponent> Presentation;
private:
    void EnterState(ESoullikeBossState NewState);
    void Strike();
    void MoveForward(float Speed, float DeltaTime);
    UPROPERTY(Transient) TObjectPtr<ASoullikeDemoCharacter> Target;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Placeholder;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> SampleIdle;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> SampleWalk;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> SampleAttack;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> SampleDeath;
    FVector Home;
    FRotator HomeRotation;
    FVector CommittedDirection;
    int32 Hits = 0;
    int32 NextPattern = 0;
};
