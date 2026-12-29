#include "SoullikeTrainingEnemy.h"
#include "SoullikeDemoCharacter.h"
#include "AIController.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/ChildActorComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

ASoullikeTrainingEnemy::ASoullikeTrainingEnemy()
{
    PrimaryActorTick.bCanEverTick = true;
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
    AIControllerClass = AAIController::StaticClass();
    bUseControllerRotationYaw = false;
    GetCapsuleComponent()->InitCapsuleSize(40.f,90.f);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    GetMesh()->SetRelativeLocation(FVector(0,0,-90));
    GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> Body(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
    GetMesh()->SetSkeletalMesh(Body.Object);
    GetCharacterMovement()->MaxWalkSpeed = 170.f;
    Club = CreateDefaultSubobject<UChildActorComponent>(TEXT("ClubVisual"));
    Club->SetupAttachment(GetMesh(),TEXT("hand_r"));
    Club->SetRelativeRotation(FRotator(0,-90,0));
    static ConstructorHelpers::FClassFinder<AActor> ClubClass(TEXT("/Game/Prototype/Visuals/BP_Imae_Club"));
    Club->SetChildActorClass(ClubClass.Class);
    Mask = CreateDefaultSubobject<UChildActorComponent>(TEXT("MaskVisual"));
    Mask->SetupAttachment(GetMesh(),TEXT("head"));
    static ConstructorHelpers::FClassFinder<AActor> MaskClass(TEXT("/Game/Prototype/Visuals/BP_Imae_Mask"));
    Mask->SetChildActorClass(MaskClass.Class);
    IdleClip = LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
    WalkClip = LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd"));
    AttackClip = LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01.MM_Attack_01"));
    HitClip = LoadObject<UAnimSequence>(nullptr,TEXT("/Game/CppDemo/AS_CPPHitReact.AS_CPPHitReact"));
    DeathClip = LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_01.MM_Death_Front_01"));
}
void ASoullikeTrainingEnemy::PlayClip(UAnimSequence* Clip, bool bLoop) { if (Clip) GetMesh()->PlayAnimation(Clip,bLoop); }
void ASoullikeTrainingEnemy::BeginPlay()
{
    Super::BeginPlay(); Home = GetActorLocation(); ResetEnemy();
    if (Club->GetChildActor()) Club->GetChildActor()->SetActorEnableCollision(false);
    if (Mask->GetChildActor()) Mask->GetChildActor()->SetActorEnableCollision(false);
}
void ASoullikeTrainingEnemy::ResetEnemy()
{
    Health = 100.f; Stagger = 0.f; AttackTime = -1.f; Hits = 0; Cooldown = 1.f; bWalking = false;
    SetActorLocation(Home,false,nullptr,ETeleportType::TeleportPhysics);
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    GetCharacterMovement()->StopMovementImmediately();
    PlayClip(IdleClip,true);
}
void ASoullikeTrainingEnemy::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (Mask->GetChildActor())
    {
        Mask->GetChildActor()->SetActorLocation(GetMesh()->GetBoneLocation(TEXT("head"))+GetActorForwardVector()*5.f+FVector(0,0,5));
        Mask->GetChildActor()->SetActorRotation(GetActorRotation());
    }
    if (Health <= 0.f) return;
    auto* Player = Cast<ASoullikeDemoCharacter>(UGameplayStatics::GetPlayerCharacter(this,0));
    if (!Player || Player->Combat->Health <= 0.f) return;
    Cooldown = FMath::Max(0.f,Cooldown-DeltaTime);
    if (Stagger > 0.f) { Stagger -= DeltaTime; if (Stagger <= 0.f) PlayClip(IdleClip,true); return; }
    const FVector Offset = Player->GetActorLocation()-GetActorLocation();
    if (AttackTime >= 0.f)
    {
        AttackTime += DeltaTime;
        if (Hits == 0 && AttackTime >= .55f) { Strike(); Hits = 1; }
        if (!bSecondSwing && AttackTime >= 1.05f) { bSecondSwing = true; PlayClip(AttackClip); }
        if (Hits == 1 && AttackTime >= 1.55f) { Strike(); Hits = 2; }
        if (AttackTime >= 2.1f) { AttackTime = -1.f; Cooldown = 1.f; PlayClip(IdleClip,true); }
        return;
    }
    if (Offset.Size2D() > 1300.f) { if (bWalking) { bWalking = false; PlayClip(IdleClip,true); } return; }
    SetActorRotation(FRotator(0,Offset.Rotation().Yaw,0));
    if (Offset.Size2D() > 160.f)
    {
        AddMovementInput(Offset.GetSafeNormal2D());
        if (!bWalking) { bWalking = true; PlayClip(WalkClip,true); }
    }
    else
    {
        GetCharacterMovement()->StopMovementImmediately();
        if (bWalking) { bWalking = false; PlayClip(IdleClip,true); }
        if (Cooldown <= 0.f) { AttackTime = 0.f; Hits = 0; bSecondSwing = false; PlayClip(AttackClip); }
    }
}
void ASoullikeTrainingEnemy::Strike()
{
    auto* Player = UGameplayStatics::GetPlayerCharacter(this,0);
    if (!Player) return;
    const FVector Offset = Player->GetActorLocation()-GetActorLocation();
    if (Offset.Size2D() > 205.f || FVector::DotProduct(GetActorForwardVector(),Offset.GetSafeNormal2D()) < .5f) return;
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(EnemyAttack),false,this);
    if (GetWorld()->LineTraceSingleByChannel(Hit,GetActorLocation(),Player->GetActorLocation(),ECC_Visibility,Query) && Hit.GetActor() != Player) return;
    UGameplayStatics::ApplyDamage(Player,20.f,GetController(),this,nullptr);
}
float ASoullikeTrainingEnemy::TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer)
{
    if (Health <= 0.f || !FMath::IsFinite(Damage) || Damage <= 0.f) return 0.f;
    const float Applied = FMath::Min(Health,Damage);
    Health -= Applied; AttackTime = -1.f; Stagger = .35f; Cooldown = .75f; bWalking = false;
    GetCharacterMovement()->StopMovementImmediately();
    PlayClip(Health <= 0.f ? DeathClip : HitClip);
    if (Health <= 0.f) GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    return Applied;
}
