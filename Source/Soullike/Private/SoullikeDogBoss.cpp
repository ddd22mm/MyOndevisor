#include "SoullikeDogBoss.h"
#include "SoullikeDemoCharacter.h"
#include "SoullikeDemoSettings.h"
#include "SoullikeCharacterPresentation.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

FSoullikeDogAttack FSoullikeDogAttack::For(ESoullikeDogPattern Pattern)
{
    // Base damage precedes the Dog multiplier. Values remain development tuning.
    switch (Pattern)
    {
    case ESoullikeDogPattern::PawScratch2Hit: return {.65f,.70f,.90f,220.f,20.f,.40f,0.f,false};
    case ESoullikeDogPattern::ShortPounceBite: return {.90f,.55f,1.20f,210.f,26.f,-1.f,700.f,false};
    case ESoullikeDogPattern::WarningBarkPush: return {1.0f,.30f,1.0f,330.f,12.f,-1.f,0.f,false};
    case ESoullikeDogPattern::BloodScentTrack: return {1.20f,.90f,1.35f,220.f,18.f,-1.f,600.f,false};
    case ESoullikeDogPattern::BiteAndShakeGrab: return {1.10f,.40f,1.50f,200.f,24.f,-1.f,0.f,true};
    default: return For(ESoullikeDogPattern::PawScratch2Hit);
    }
}

ASoullikeDogBoss::ASoullikeDogBoss()
{
    PrimaryActorTick.bCanEverTick = true;
    bUseControllerRotationYaw = false;
    GetCapsuleComponent()->InitCapsuleSize(65.f,90.f);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetMesh()->SetRelativeLocation(FVector(0,0,-90));
    GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
    // Reuse the existing sample mannequin and clips until the dedicated dog rig arrives.
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> SampleMesh(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
    GetMesh()->SetSkeletalMesh(SampleMesh.Object);
    GetMesh()->SetRelativeScale3D(FVector(1.2f));
    Placeholder = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DogPlaceholder"));
    Placeholder->SetupAttachment(RootComponent);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Cube.Cube"));
    Placeholder->SetStaticMesh(Shape.Object);
    Placeholder->SetRelativeScale3D(FVector(1.6f,.9f,1.0f));
    Placeholder->SetRelativeLocation(FVector(0,0,-30));
    Placeholder->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Presentation = CreateDefaultSubobject<USoullikePresentationComponent>(TEXT("Presentation"));
    GetCharacterMovement()->bRunPhysicsWithNoController = true;
    GetCharacterMovement()->MaxWalkSpeed = 230.f;
    SampleIdle = LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
    SampleWalk = LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd"));
    SampleAttack = LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01.MM_Attack_01"));
    SampleDeath = LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_01.MM_Death_Front_01"));
}

void ASoullikeDogBoss::BeginPlay()
{
    Super::BeginPlay();
    Home = GetActorLocation();
    HomeRotation = GetActorRotation();
    auto* Profile = GetDefault<USoullikeDemoSettings>()->DogPresentation.LoadSynchronous();
    Presentation->Configure(GetMesh(),Profile);
    Placeholder->SetVisibility(GetMesh()->GetSkeletalMeshAsset() == nullptr);
    ResetEncounter();
}

void ASoullikeDogBoss::ResetEncounter()
{
    Target = nullptr;
    Health = FMath::Max(1.f,MaxHealth);
    Hits = NextPattern = 0;
    CommittedDirection = FVector::ZeroVector;
    GetCharacterMovement()->StopMovementImmediately();
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    SetActorLocationAndRotation(Home,HomeRotation,false,nullptr,ETeleportType::TeleportPhysics);
    EnterState(ESoullikeBossState::Waiting);
}

void ASoullikeDogBoss::StartEncounter(ASoullikeDemoCharacter* Player)
{
    if (!IsValid(Player) || Player->Combat->Health <= 0.f || IsDefeated()) return;
    Target = Player;
    if (State == ESoullikeBossState::Waiting) EnterState(ESoullikeBossState::Chasing);
}

bool ASoullikeDogBoss::StartPattern(ESoullikeDogPattern NewPattern)
{
    if (!IsValid(Target) || Target->Combat->Health <= 0.f || State != ESoullikeBossState::Chasing) return false;
    if (static_cast<uint8>(NewPattern) > static_cast<uint8>(ESoullikeDogPattern::BiteAndShakeGrab)) return false;
    Pattern = NewPattern;
    Hits = 0;
    GetCharacterMovement()->StopMovementImmediately();
    const FVector Direction = Target->GetActorLocation()-GetActorLocation();
    SetActorRotation(FRotator(0,Direction.Rotation().Yaw,0));
    EnterState(ESoullikeBossState::Telegraph);
    return true;
}

void ASoullikeDogBoss::EnterState(ESoullikeBossState NewState)
{
    State = NewState;
    StateTime = 0.f;
    const auto Attack = FSoullikeDogAttack::For(Pattern);
    static const ESoullikeMotion Warning[] = {ESoullikeMotion::PawWarning,ESoullikeMotion::PounceWarning,ESoullikeMotion::BarkWarning,ESoullikeMotion::TrackWarning,ESoullikeMotion::GrabWarning};
    static const ESoullikeMotion Motion[] = {ESoullikeMotion::PawScratch,ESoullikeMotion::Pounce,ESoullikeMotion::Bark,ESoullikeMotion::Track,ESoullikeMotion::Grab};
    const int32 Index = static_cast<int32>(Pattern);
    if (State == ESoullikeBossState::Waiting) Presentation->Play(ESoullikeMotion::Idle,SampleIdle,true);
    else if (State == ESoullikeBossState::Chasing) Presentation->Play(ESoullikeMotion::Walk,SampleWalk,true);
    else if (State == ESoullikeBossState::Telegraph) Presentation->Play(Warning[Index],SampleIdle,false,Attack.Warning);
    else if (State == ESoullikeBossState::Attacking)
    {
        CommittedDirection = GetActorForwardVector();
        Presentation->Play(Motion[Index],SampleAttack,false,Attack.Active);
    }
    else if (State == ESoullikeBossState::Recovery) Presentation->Play(ESoullikeMotion::Recovery,SampleIdle,false,Attack.Recovery*Attack.RecoveryMultiplier);
    else if (State == ESoullikeBossState::Defeated) Presentation->Play(ESoullikeMotion::Death,SampleDeath);
}

void ASoullikeDogBoss::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (State == ESoullikeBossState::Waiting)
    {
        auto* Player = Cast<ASoullikeDemoCharacter>(UGameplayStatics::GetPlayerCharacter(this,0));
        if (Player && FVector::Dist2D(Player->GetActorLocation(),GetActorLocation()) < 1100.f) StartEncounter(Player);
    }
    AdvanceEncounter(DeltaTime);
}

void ASoullikeDogBoss::MoveForward(float Speed, float DeltaTime)
{
    FHitResult Hit;
    AddActorWorldOffset(CommittedDirection*Speed*DeltaTime,true,&Hit);
}

void ASoullikeDogBoss::AdvanceEncounter(float DeltaTime)
{
    if (!FMath::IsFinite(DeltaTime) || DeltaTime <= 0.f || IsDefeated() || State == ESoullikeBossState::Waiting) return;
    if (!IsValid(Target) || Target->Combat->Health <= 0.f)
    {
        Target = nullptr;
        GetCharacterMovement()->StopMovementImmediately();
        EnterState(ESoullikeBossState::Waiting);
        return;
    }
    // Bound travel and process state boundaries in order even during a frame hitch.
    float Remaining = FMath::Min(DeltaTime,5.f);
    while (Remaining > KINDA_SMALL_NUMBER && IsEngaged())
    {
        const float Step = FMath::Min(Remaining,.025f);
        Remaining -= Step;
        StateTime += Step;
        const FVector Offset = Target->GetActorLocation()-GetActorLocation();
        const auto Attack = FSoullikeDogAttack::For(Pattern);
        if (State == ESoullikeBossState::Chasing)
        {
            SetActorRotation(FRotator(0,Offset.Rotation().Yaw,0));
            CommittedDirection = Offset.GetSafeNormal2D();
            if (Offset.Size2D() > 185.f) MoveForward(230.f,Step);
            if (Offset.Size2D() <= 185.f && StateTime >= .45f)
            {
                StartPattern(static_cast<ESoullikeDogPattern>(NextPattern));
                NextPattern = (NextPattern+1)%5;
            }
        }
        else if (State == ESoullikeBossState::Telegraph)
        {
            // Only blood-scent follows during its warning; all strikes commit direction.
            if (Pattern == ESoullikeDogPattern::BloodScentTrack)
                SetActorRotation(FRotator(0,Offset.Rotation().Yaw,0));
            if (StateTime >= Attack.Warning) EnterState(ESoullikeBossState::Attacking);
        }
        else if (State == ESoullikeBossState::Attacking)
        {
            if (Attack.TravelSpeed > 0.f) MoveForward(Attack.TravelSpeed,Step);
            const float FirstHit = Attack.TravelSpeed > 0.f ? Attack.Active*.70f : .10f;
            if (Hits == 0 && StateTime >= FirstHit) { Hits = 1; Strike(); }
            if (Attack.SecondHit > 0.f && Hits == 1 && StateTime >= Attack.SecondHit) { Hits = 2; Strike(); }
            if (Target->Combat->Health <= 0.f)
            {
                Target = nullptr;
                EnterState(ESoullikeBossState::Waiting);
                return;
            }
            if (StateTime >= Attack.Active) EnterState(ESoullikeBossState::Recovery);
        }
        else if (State == ESoullikeBossState::Recovery && StateTime >= Attack.Recovery*Attack.RecoveryMultiplier)
            EnterState(ESoullikeBossState::Chasing);
    }
}

void ASoullikeDogBoss::Strike()
{
    if (!IsValid(Target) || Target->Combat->Health <= 0.f) return;
    const auto Attack = FSoullikeDogAttack::For(Pattern);
    const FVector Offset = Target->GetActorLocation()-GetActorLocation();
    if (Offset.Size2D() > Attack.Range || FMath::Abs(Offset.Z) > 110.f) return;
    if (Pattern != ESoullikeDogPattern::WarningBarkPush && FVector::DotProduct(CommittedDirection,Offset.GetSafeNormal2D()) < .35f) return;
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(DogStrike),false,this);
    if (GetWorld()->LineTraceSingleByChannel(Hit,GetActorLocation(),Target->GetActorLocation(),ECC_Visibility,Query) && Hit.GetActor() != Target) return;
    const float Applied = Target->Combat->ReceiveHit(Attack.Damage*Attack.DamageMultiplier,
        !Attack.bGrab && FVector::DotProduct(Target->GetActorForwardVector(),-Offset.GetSafeNormal2D()) >= .342020f,
        Attack.bGrab);
    if (Applied > 0.f && Target->Combat->Health > 0.f)
    {
        if (Attack.bGrab) Target->Combat->ApplyGrabHold(.80f);
        else if (Pattern == ESoullikeDogPattern::WarningBarkPush)
            Target->LaunchCharacter(Offset.GetSafeNormal2D()*320.f+FVector(0,0,100),true,true);
    }
}

float ASoullikeDogBoss::TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer)
{
    if (IsDefeated() || !FMath::IsFinite(Damage) || Damage <= 0.f) return 0.f;
    if (State == ESoullikeBossState::Waiting)
    {
        auto* Player = Cast<ASoullikeDemoCharacter>(Causer);
        if (!Player && Causer) Player = Cast<ASoullikeDemoCharacter>(Causer->GetOwner());
        StartEncounter(Player);
    }
    const float Applied = FMath::Min(Health,Damage);
    Health -= Applied;
    // Ordinary hits do not cancel boss telegraphs or attacks (prevents light-attack stun lock).
    if (Health <= 0.f)
    {
        GetCharacterMovement()->StopMovementImmediately();
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        EnterState(ESoullikeBossState::Defeated);
        UE_LOG(LogTemp,Display,TEXT("Soullike: Dog boss defeated in development encounter; chapter progression unchanged."));
    }
    return Applied;
}

const TCHAR* ASoullikeDogBoss::GetPatternLabel() const
{
    switch (Pattern)
    {
    case ESoullikeDogPattern::PawScratch2Hit: return TEXT("Paw scratch - two hits");
    case ESoullikeDogPattern::ShortPounceBite: return TEXT("Pounce bite - dodge sideways");
    case ESoullikeDogPattern::WarningBarkPush: return TEXT("Warning bark - leave the radius");
    case ESoullikeDogPattern::BloodScentTrack: return TEXT("Blood scent - tracks until launch");
    case ESoullikeDogPattern::BiteAndShakeGrab: return TEXT("Bite and shake - dodge, cannot guard");
    default: return TEXT("");
    }
}
