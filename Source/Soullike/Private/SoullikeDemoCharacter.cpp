#include "SoullikeDemoCharacter.h"
#include "SoullikeTrainingEnemy.h"
#include "SoullikeDogBoss.h"
#include "SoullikeDemoSettings.h"
#include "SoullikeArrow.h"
#include "SoullikeInputBindings.h"
#include "SoullikeRoyalTomb.h"
#include "SoullikePlayerController.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/ChildActorComponent.h"
#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

ASoullikeDemoCharacter::ASoullikeDemoCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(35.f,90.f);
    GetMesh()->SetRelativeLocation(FVector(0,0,-90));
    GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> Body(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
    GetMesh()->SetSkeletalMesh(Body.Object);
    GetCharacterMovement()->MaxWalkSpeed = 350.f;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    bUseControllerRotationYaw = false;
    SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
    SpringArm->SetupAttachment(RootComponent);
    SpringArm->TargetArmLength = 420.f;
    SpringArm->SocketOffset = FVector(0,50,65);
    SpringArm->bUsePawnControlRotation = true;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(SpringArm);
    Combat = CreateDefaultSubobject<USoullikeCombatComponent>(TEXT("Combat"));
    Presentation = CreateDefaultSubobject<USoullikePresentationComponent>(TEXT("Presentation"));
    Sword = CreateDefaultSubobject<UChildActorComponent>(TEXT("SwordVisual"));
    Sword->SetupAttachment(GetMesh(),TEXT("hand_r"));
    Sword->SetRelativeRotation(FRotator(0,-90,0));
    static ConstructorHelpers::FClassFinder<AActor> SwordClass(TEXT("/Game/Prototype/Visuals/BP_Hwando_Sample"));
    Sword->SetChildActorClass(SwordClass.Class);
    Bow = CreateDefaultSubobject<UChildActorComponent>(TEXT("BowVisual"));
    Bow->SetupAttachment(GetMesh(),TEXT("hand_l"));
    static ConstructorHelpers::FClassFinder<AActor> BowClass(TEXT("/Game/Prototype/Visuals/BP_Gakgung_Sample"));
    Bow->SetChildActorClass(BowClass.Class);
    IdleClip = LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
    WalkClip = LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd"));
    JumpClip = LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Jump.MM_Jump"));
    LightClip = LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01.MM_Attack_01"));
    HeavyClip = LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_ChargedAttack.MM_ChargedAttack"));
    HitClip = LoadObject<UAnimSequence>(nullptr,TEXT("/Game/CppDemo/AS_CPPHitReact.AS_CPPHitReact"));
    DeathClip = LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_01.MM_Death_Front_01"));
    BowClip = LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Prototype/Visuals/AS_BowDraw.AS_BowDraw"));
}

void ASoullikeDemoCharacter::BeginPlay()
{
    Super::BeginPlay();
    SpawnLocation = GetActorLocation();
    if (ASoullikeRoyalTomb::IsRoyalTomb(GetWorld()))
    {
        Combat->bBowUnlocked = false;
        Combat->ResetResources();
    }
    auto* Profile = GetDefault<USoullikeDemoSettings>()->PlayerPresentation.LoadSynchronous();
    if (Presentation->Configure(GetMesh(),Profile))
    {
        const bool bSwordSocket = GetMesh()->DoesSocketExist(Profile->SwordSocket);
        const bool bBowSocket = GetMesh()->DoesSocketExist(Profile->BowSocket);
        if (bSwordSocket)
        {
            Sword->AttachToComponent(GetMesh(),FAttachmentTransformRules::SnapToTargetNotIncludingScale,Profile->SwordSocket);
            Sword->SetRelativeTransform(Profile->SwordTransform);
        }
        if (bBowSocket)
        {
            Bow->AttachToComponent(GetMesh(),FAttachmentTransformRules::SnapToTargetNotIncludingScale,Profile->BowSocket);
            Bow->SetRelativeTransform(Profile->BowTransform);
        }
        if (!bSwordSocket || !bBowSocket)
            UE_LOG(LogTemp,Warning,TEXT("Soullike: custom player rig is missing configured weapon sockets."));
    }
    Combat->OnActionStarted.AddUObject(this,&ASoullikeDemoCharacter::ActionStarted);
    Combat->OnActionCommitted.AddUObject(this,&ASoullikeDemoCharacter::ActionCommitted);
    Combat->OnActionFinished.AddUObject(this,&ASoullikeDemoCharacter::ActionFinished);
    Bow->SetVisibility(false,true);
    if (Sword->GetChildActor()) Sword->GetChildActor()->SetActorEnableCollision(false);
    if (Bow->GetChildActor()) { Bow->GetChildActor()->SetActorEnableCollision(false); Bow->GetChildActor()->SetActorHiddenInGame(true); }
    PlayMotion(ESoullikeMotion::Idle,IdleClip,true);
    if (auto* PC = Cast<APlayerController>(GetController()))
    {
        PC->SetControlRotation(FRotator(-15,GetActorRotation().Yaw,0));
        PC->SetInputMode(FInputModeGameOnly());
        PC->bShowMouseCursor = false;
    }
}

void ASoullikeDemoCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindKey(FSoullikeInputBindings::Attack(),IE_Pressed,this,&ASoullikeDemoCharacter::Light);
    Input->BindKey(FSoullikeInputBindings::Jump(),IE_Pressed,this,&ASoullikeDemoCharacter::Jump);
    Input->BindKey(FSoullikeInputBindings::Jump(),IE_Released,this,&ASoullikeDemoCharacter::StopJumping);
    Input->BindKey(FSoullikeInputBindings::DodgeSprint(),IE_Pressed,this,&ASoullikeDemoCharacter::DodgeSprintPressed);
    Input->BindKey(FSoullikeInputBindings::DodgeSprint(),IE_Released,this,&ASoullikeDemoCharacter::DodgeSprintReleased);
    Input->BindKey(FSoullikeInputBindings::Item(),IE_Pressed,this,&ASoullikeDemoCharacter::Heal);
    Input->BindKey(FSoullikeInputBindings::PrimaryWeapon(),IE_Pressed,this,&ASoullikeDemoCharacter::SelectPrimaryWeapon);
    Input->BindKey(FSoullikeInputBindings::SecondaryWeapon(),IE_Pressed,this,&ASoullikeDemoCharacter::SelectSecondaryWeapon);
    Input->BindKey(EKeys::MouseScrollUp,IE_Pressed,this,&ASoullikeDemoCharacter::ScrollUp);
    Input->BindKey(EKeys::MouseScrollDown,IE_Pressed,this,&ASoullikeDemoCharacter::ScrollDown);
    Input->BindKey(FSoullikeInputBindings::Guard(),IE_Pressed,this,&ASoullikeDemoCharacter::GuardOn);
    Input->BindKey(FSoullikeInputBindings::Guard(),IE_Released,this,&ASoullikeDemoCharacter::GuardOff);
    Input->BindKey(FSoullikeInputBindings::Interact(),IE_Pressed,this,&ASoullikeDemoCharacter::Interact);
    Input->BindKey(FSoullikeInputBindings::LockOn(),IE_Pressed,this,&ASoullikeDemoCharacter::ToggleLockOn);
    Input->BindKey(FSoullikeInputBindings::LockOnMouse(),IE_Pressed,this,&ASoullikeDemoCharacter::ToggleLockOn);
}

void ASoullikeDemoCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    auto* PC = Cast<APlayerController>(GetController());
    if (!PC) return;
    float MouseX, MouseY;
    PC->GetInputMouseDelta(MouseX,MouseY);
    if (IsValid(LockTarget) && (LockTarget->IsDefeated() || Combat->Health <= 0.f
        || FVector::Dist2D(GetActorLocation(),LockTarget->GetActorLocation()) > 2200.f)) LockTarget = nullptr;
    GetCharacterMovement()->bOrientRotationToMovement = !IsValid(LockTarget) && !(Combat->Action == ESoullikeAction::Dodge && bBackstepping);
    if (IsValid(LockTarget))
    {
        const FVector Aim = LockTarget->GetActorLocation()-Camera->GetComponentLocation();
        const FRotator Desired = Aim.Rotation();
        PC->SetControlRotation(FMath::RInterpTo(PC->GetControlRotation(),Desired,DeltaTime,8.f));
        if (Combat->IsIdle())
            SetActorRotation(FRotator(0,(LockTarget->GetActorLocation()-GetActorLocation()).Rotation().Yaw,0));
    }
    else
    {
        const auto* LocalController = Cast<ASoullikePlayerController>(PC);
        const float Sensitivity = LocalController ? LocalController->GetMouseSensitivity() : 1.f;
        AddControllerYawInput(MouseX*Sensitivity);
        AddControllerPitchInput(-MouseY*Sensitivity);
    }
    Combat->SetGuard(bGuardHeld);
    if (Combat->IsIdle() && bGuardVisual != Combat->bGuarding)
    {
        bGuardVisual = Combat->bGuarding;
        bWalking = false;
        PlayMotion(bGuardVisual ? ESoullikeMotion::Guard : ESoullikeMotion::Idle,IdleClip,true);
    }
    UpdateWeaponVisuals();
    if (Combat->Action == ESoullikeAction::Dodge)
        AddMovementInput(DodgeDirection,2.f);
    if (bDodgeSprintHeld) DodgeSprintHeldSeconds += DeltaTime;
    if (!Combat->IsIdle()) { bSprinting = false; return; }
    const float Forward = float(PC->IsInputKeyDown(EKeys::W)) - float(PC->IsInputKeyDown(EKeys::S));
    const float Right = float(PC->IsInputKeyDown(EKeys::D)) - float(PC->IsInputKeyDown(EKeys::A));
    const FRotator Yaw(0,PC->GetControlRotation().Yaw,0);
    AddMovementInput(Yaw.Vector(),Forward);
    AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y),Right);
    const bool bWalkingModifier = PC->IsInputKeyDown(EKeys::LeftAlt) || PC->IsInputKeyDown(EKeys::RightAlt);
    bSprinting = bDodgeSprintHeld && DodgeSprintHeldSeconds >= FSoullikeInputBindings::SprintHoldSeconds
        && (Forward != 0.f || Right != 0.f) && !Combat->bGuarding && !bWalkingModifier
        && GetCharacterMovement()->IsMovingOnGround() && Combat->Stamina > 0.f;
    const auto* Settings = GetDefault<USoullikeDemoSettings>();
    if (bSprinting && HasActiveCombat()) bSprinting = Combat->SpendSprintStamina(Settings->SprintStaminaPerSecond*DeltaTime);
    GetCharacterMovement()->MaxWalkSpeed = (Combat->bGuarding || bWalkingModifier) ? 160.f : (bSprinting ? Settings->SprintSpeed : 350.f);
    if (GetCharacterMovement()->IsFalling()) return;
    const bool bMoving = GetVelocity().SizeSquared2D() > 100.f;
    if (bMoving != bWalking)
    {
        bWalking = bMoving;
        PlayMotion(bWalking ? ESoullikeMotion::Walk : (Combat->bGuarding ? ESoullikeMotion::Guard : ESoullikeMotion::Idle),bWalking ? WalkClip : IdleClip,true);
    }
}

void ASoullikeDemoCharacter::UpdateWeaponVisuals()
{
    auto* Visual = Bow->GetChildActor();
    if (!Visual || !Combat->bBowEquipped) return;
    Visual->SetActorRotation(GetActorRotation());
    // Reuse the existing bow's appearance-only string deformation. All timing,
    // input, ammo, projectile spawning and interruption decisions stay native.
    if (auto* DrawFunction = Visual->FindFunction(TEXT("SetDrawAmount")))
    {
        struct FDrawParams { float Amount; } Params{0.f};
        if (Combat->Action == ESoullikeAction::Shoot)
            Params.Amount = Combat->Elapsed < .7f ? FMath::Clamp(Combat->Elapsed/.7f,0.f,1.f)
                : FMath::Clamp(1.f-(Combat->Elapsed-.7f)/.12f,0.f,1.f);
        Visual->ProcessEvent(DrawFunction,&Params);
    }
}

void ASoullikeDemoCharacter::PlayMotion(ESoullikeMotion Motion, UAnimSequence* Clip, bool bLoop, float Duration)
{
    Presentation->Play(Motion,Clip,bLoop,Duration);
}
void ASoullikeDemoCharacter::Light() { Combat->Request(IsShiftHeld() ? ESoullikeAction::Heavy : ESoullikeAction::Light); }
void ASoullikeDemoCharacter::Heavy() { Combat->Request(ESoullikeAction::Heavy); }
void ASoullikeDemoCharacter::Heal() { Combat->Request(ESoullikeAction::Heal); }
void ASoullikeDemoCharacter::SwitchWeapon() { Combat->Request(ESoullikeAction::SwitchWeapon); }
void ASoullikeDemoCharacter::GuardOn() { bGuardHeld = !IsShiftHeld(); }
void ASoullikeDemoCharacter::GuardOff() { bGuardHeld = false; Combat->SetGuard(false); }
void ASoullikeDemoCharacter::ToggleLockOn()
{
    if (Combat->Health <= 0.f) return;
    if (IsValid(LockTarget)) { LockTarget = nullptr; return; }
    float Best = 1500.f;
    for (TActorIterator<ASoullikeDogBoss> It(GetWorld()); It; ++It)
    {
        const float Distance = FVector::Dist2D(GetActorLocation(),It->GetActorLocation());
        if (!It->IsDefeated() && Distance < Best) { Best = Distance; LockTarget = *It; }
    }
}
void ASoullikeDemoCharacter::Dodge()
{
    if (!GetCharacterMovement()->IsMovingOnGround()) return;
    DodgeDirection = GetDesiredMoveDirection();
    bBackstepping = DodgeDirection.IsNearlyZero();
    if (bBackstepping) DodgeDirection = -GetActorForwardVector();
    Combat->Request(ESoullikeAction::Dodge);
}

bool ASoullikeDemoCharacter::IsShiftHeld() const
{
    const auto* PC = Cast<APlayerController>(GetController());
    return PC && (PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift));
}

FVector ASoullikeDemoCharacter::GetDesiredMoveDirection() const
{
    const auto* PC = Cast<APlayerController>(GetController());
    if (!PC) return FVector::ZeroVector;
    const float Forward = float(PC->IsInputKeyDown(EKeys::W))-float(PC->IsInputKeyDown(EKeys::S));
    const float Right = float(PC->IsInputKeyDown(EKeys::D))-float(PC->IsInputKeyDown(EKeys::A));
    const FRotator Yaw(0,PC->GetControlRotation().Yaw,0);
    return (Yaw.Vector()*Forward+FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y)*Right).GetSafeNormal2D();
}

bool ASoullikeDemoCharacter::HasActiveCombat() const
{
    for (TActorIterator<ASoullikeDogBoss> It(GetWorld()); It; ++It) if (It->IsEngaged()) return true;
    for (TActorIterator<ASoullikeTrainingEnemy> It(GetWorld()); It; ++It)
        if (It->Health>0.f && FVector::Dist2D(GetActorLocation(),It->GetActorLocation())<1300.f) return true;
    return false;
}

void ASoullikeDemoCharacter::DodgeSprintPressed()
{
    if (!bDodgeSprintHeld) { bDodgeSprintHeld = true; DodgeSprintHeldSeconds = 0.f; }
}

void ASoullikeDemoCharacter::DodgeSprintReleased()
{
    if (!bDodgeSprintHeld) return;
    const bool bWasSprinting = bSprinting;
    bDodgeSprintHeld = bSprinting = false;
    DodgeSprintHeldSeconds = 0.f;
    if (!bWasSprinting) Dodge();
}

void ASoullikeDemoCharacter::SelectPrimaryWeapon() { if (Combat->bBowEquipped) SwitchWeapon(); }
void ASoullikeDemoCharacter::SelectSecondaryWeapon() { if (!Combat->bBowEquipped) SwitchWeapon(); }
void ASoullikeDemoCharacter::ScrollUp() { if (IsShiftHeld()) SelectPrimaryWeapon(); }
void ASoullikeDemoCharacter::ScrollDown() { if (IsShiftHeld()) SelectSecondaryWeapon(); }

void ASoullikeDemoCharacter::Jump()
{
    if (!Combat->IsIdle() || !GetCharacterMovement()->IsMovingOnGround()) return;
    Super::Jump();
    PlayMotion(ESoullikeMotion::Jump,JumpClip);
}

void ASoullikeDemoCharacter::Landed(const FHitResult& Hit)
{
    Super::Landed(Hit);
    if (Combat->IsIdle()) { bWalking = false; PlayMotion(ESoullikeMotion::Idle,IdleClip,true); }
}

void ASoullikeDemoCharacter::ActionStarted(ESoullikeAction Action)
{
    GetCharacterMovement()->StopMovementImmediately();
    bGuardVisual = false;
    const float Duration = Combat->GetActionDuration();
    if (Action == ESoullikeAction::Light) PlayMotion(ESoullikeMotion::Light,LightClip,false,Duration);
    else if (Action == ESoullikeAction::Heavy) PlayMotion(ESoullikeMotion::Heavy,HeavyClip,false,Duration);
    else if (Action == ESoullikeAction::Shoot)
    {
        if (Controller) SetActorRotation(FRotator(0,Controller->GetControlRotation().Yaw,0));
        PlayMotion(ESoullikeMotion::Shoot,BowClip,false,Duration);
    }
    else if (Action == ESoullikeAction::Hit) PlayMotion(ESoullikeMotion::Hit,HitClip,false,Duration);
    else if (Action == ESoullikeAction::Dead) PlayMotion(ESoullikeMotion::Death,DeathClip);
    else if (Action == ESoullikeAction::Dodge)
    {
        PlayMotion(ESoullikeMotion::Dodge,WalkClip,!Presentation->HasCustomRig(),Duration);
        if (!Presentation->HasCustomRig()) GetMesh()->SetPlayRate(2.f);
    }
    else if (Action == ESoullikeAction::Heal) PlayMotion(ESoullikeMotion::Heal,IdleClip,false,Duration);
    else if (Action == ESoullikeAction::SwitchWeapon) PlayMotion(ESoullikeMotion::SwitchWeapon,IdleClip,false,Duration);
    else PlayMotion(ESoullikeMotion::Idle,IdleClip,true);
}

void ASoullikeDemoCharacter::ActionCommitted(ESoullikeAction Action)
{
    if (Action == ESoullikeAction::SwitchWeapon)
    {
        Sword->SetVisibility(!Combat->bBowEquipped,true);
        Bow->SetVisibility(Combat->bBowEquipped,true);
        if (Sword->GetChildActor()) Sword->GetChildActor()->SetActorHiddenInGame(Combat->bBowEquipped);
        if (Bow->GetChildActor()) Bow->GetChildActor()->SetActorHiddenInGame(!Combat->bBowEquipped);
    }
    else if (Action == ESoullikeAction::Light || Action == ESoullikeAction::Heavy)
    {
        const float Range = Action == ESoullikeAction::Heavy ? 220.f : 190.f;
        const auto* Settings = GetDefault<USoullikeDemoSettings>();
        for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
        {
            if (!Cast<ASoullikeTrainingEnemy>(*It) && !Cast<ASoullikeDogBoss>(*It)) continue;
            const FVector Offset = It->GetActorLocation() - GetActorLocation();
            if (Offset.Size2D() > Range || FMath::Abs(Offset.Z) > 110.f || FVector::DotProduct(GetActorForwardVector(),Offset.GetSafeNormal2D()) < .5f) continue;
            FHitResult Obstacle;
            FCollisionQueryParams Query(SCENE_QUERY_STAT(Sword),false,this);
            if (GetWorld()->LineTraceSingleByChannel(Obstacle,GetActorLocation(),It->GetActorLocation(),ECC_Visibility,Query)
                && Obstacle.GetActor() != *It) continue;
            UGameplayStatics::ApplyDamage(*It,Action == ESoullikeAction::Heavy ? Settings->HeavyDamage : Settings->LightDamage,GetController(),this,nullptr);
        }
    }
    else if (Action == ESoullikeAction::Shoot)
    {
        const FVector Start = GetActorLocation() + GetActorForwardVector()*65.f + FVector(0,0,25);
        FVector Aim = Camera->GetComponentLocation() + Camera->GetForwardVector()*1800.f;
        FHitResult Hit;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(BowAim),false,this);
        if (GetWorld()->LineTraceSingleByChannel(Hit,Camera->GetComponentLocation(),Aim,ECC_Visibility,Query)) Aim = Hit.ImpactPoint;
        const FVector Direction = (Aim-Start).GetSafeNormal();
        FActorSpawnParameters Params; Params.Owner = this; Params.Instigator = this;
        if (auto* Arrow = GetWorld()->SpawnActor<ASoullikeArrow>(ASoullikeArrow::StaticClass(),Start,Direction.Rotation(),Params))
            Arrow->Velocity = Direction*2400.f;
    }
}

void ASoullikeDemoCharacter::ActionFinished(ESoullikeAction Action)
{
    bWalking = false;
    PlayMotion(ESoullikeMotion::Idle,IdleClip,true);
}

float ASoullikeDemoCharacter::TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer)
{
    const FVector Direction = Causer ? (Causer->GetActorLocation()-GetActorLocation()).GetSafeNormal2D() : -GetActorForwardVector();
    return Combat->ReceiveHit(Damage,FVector::DotProduct(GetActorForwardVector(),Direction) >= .342020f);
}

void ASoullikeDemoCharacter::Interact()
{
    // Only the known checkpoint can reset a living player. Death respawns there, never in-place.
    if (Combat->Action == ESoullikeAction::Dead) { Rest(); return; }
    if (!Combat->IsIdle()) return;
    if (auto* Tomb = ASoullikeRoyalTomb::Find(GetWorld()))
        if (Tomb->UseShortcut(this)) return;
    for (TActorIterator<ASoullikeDogBoss> It(GetWorld()); It; ++It)
        if (!It->IsDefeated() && (It->IsEngaged() || FVector::Dist2D(GetActorLocation(),It->GetActorLocation()) < 1300.f)) return;
    for (TActorIterator<ASoullikeTrainingEnemy> It(GetWorld()); It; ++It)
        if (It->Health > 0.f && FVector::Dist2D(GetActorLocation(),It->GetActorLocation()) < 1300.f) return;
    if (auto* Tomb = ASoullikeRoyalTomb::Find(GetWorld()))
        if (Tomb->UseCheckpoint(this)) return;
    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
        if (It->ActorHasTag(TEXT("CPPCheckpoint")) && FVector::Dist2D(GetActorLocation(),It->GetActorLocation()) < 250.f) { Rest(); return; }
}

void ASoullikeDemoCharacter::ReleaseHeldInputs()
{
    bDodgeSprintHeld = bSprinting = bGuardHeld = false;
    DodgeSprintHeldSeconds = 0.f;
    Combat->SetGuard(false);
    StopJumping();
    ConsumeMovementInputVector();
    GetCharacterMovement()->StopMovementImmediately();
}

void ASoullikeDemoCharacter::Rest()
{
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->ClearAccumulatedForces();
    ConsumeMovementInputVector();
    StopJumping();
    SetActorLocation(SpawnLocation,false,nullptr,ETeleportType::TeleportPhysics);
    SetActorRotation(FRotator::ZeroRotator);
    Combat->ResetResources();
    bGuardHeld = false; bWalking = false; bGuardVisual = false; LockTarget = nullptr;
    bDodgeSprintHeld = bSprinting = bBackstepping = false; DodgeSprintHeldSeconds = 0.f;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    if (auto* PC = Cast<APlayerController>(GetController())) PC->SetControlRotation(FRotator(-15,0,0));
    Sword->SetVisibility(true,true); Bow->SetVisibility(false,true);
    if (Sword->GetChildActor()) Sword->GetChildActor()->SetActorHiddenInGame(false);
    if (Bow->GetChildActor()) Bow->GetChildActor()->SetActorHiddenInGame(true);
    PlayMotion(ESoullikeMotion::Idle,IdleClip,true);
    for (TActorIterator<ASoullikeTrainingEnemy> It(GetWorld()); It; ++It) It->ResetEnemy();
    for (TActorIterator<ASoullikeDogBoss> It(GetWorld()); It; ++It)
        if (!ASoullikeRoyalTomb::IsRoyalTomb(GetWorld()) || !It->IsDefeated()) It->ResetEncounter();
    for (TActorIterator<ASoullikeArrow> It(GetWorld()); It; ++It) It->Destroy();
}
