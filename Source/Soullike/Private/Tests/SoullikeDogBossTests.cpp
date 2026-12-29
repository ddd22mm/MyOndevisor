#include "Misc/AutomationTest.h"
#include "SoullikeDogBoss.h"
#include "SoullikeDemoCharacter.h"
#include "SoullikeDemoSettings.h"
#include "SoullikeCharacterPresentation.h"
#include "Components/CapsuleComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/DamageEvents.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace
{
constexpr EAutomationTestFlags BossFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

struct FBossTestWorld
{
    UWorld* World;
    ASoullikeDemoCharacter* Player;
    ASoullikeDogBoss* Boss;
    FBossTestWorld()
    {
        const auto Initialization = UWorld::InitializationValues().AllowAudioPlayback(false)
            .RequiresHitProxies(false).CreatePhysicsScene(true).CreateNavigation(false)
            .CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false);
        // CreateWorld already initializes its persistent level and WorldSettings.
        World = UWorld::CreateWorld(EWorldType::Game,false,NAME_None,nullptr,true,ERHIFeatureLevel::Num,&Initialization);
        GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
        FActorSpawnParameters Spawn;
        Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        Player = World->SpawnActor<ASoullikeDemoCharacter>(ASoullikeDemoCharacter::StaticClass(),FVector(150,0,100),FRotator(0,180,0),Spawn);
        Boss = World->SpawnActor<ASoullikeDogBoss>(ASoullikeDogBoss::StaticClass(),FVector(0,0,100),FRotator::ZeroRotator,Spawn);
        Player->DispatchBeginPlay();
        Boss->DispatchBeginPlay();
        Player->GetCharacterMovement()->SetComponentTickEnabled(false);
        Boss->GetCharacterMovement()->SetComponentTickEnabled(false);
        Player->Combat->SetComponentTickEnabled(false);
    }
    void Reset()
    {
        Player->Combat->ResetResources();
        Player->SetActorLocation(FVector(150,0,100),false,nullptr,ETeleportType::TeleportPhysics);
        Player->SetActorRotation(FRotator(0,180,0));
        Boss->ResetEncounter();
        Boss->StartEncounter(Player);
    }
    ~FBossTestWorld()
    {
        World->DestroyWorld(false);
        GEngine->DestroyWorldContext(World);
    }
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoullikeDogPatterns,"Soullike.Native.Dog.PatternTimingAndDamage",BossFlags)
bool FSoullikeDogPatterns::RunTest(const FString& Parameters)
{
    FBossTestWorld Test;
    for (int32 Index = 0; Index < 5; ++Index)
    {
        Test.Reset();
        const auto Pattern = static_cast<ESoullikeDogPattern>(Index);
        const auto Attack = FSoullikeDogAttack::For(Pattern);
        TestTrue(TEXT("Pattern starts"),Test.Boss->StartPattern(Pattern));
        TestFalse(TEXT("Cannot replace an active warning"),Test.Boss->StartPattern(Pattern));
        Test.Boss->AdvanceEncounter(Attack.Warning-.10f);
        TestEqual(TEXT("Warning never deals damage"),Test.Player->Combat->Health,GetDefault<USoullikeDemoSettings>()->MaxHealth);
        Test.Boss->AdvanceEncounter(Attack.Active+.20f);
        const float ExpectedDamage = Attack.Damage*.75f*(Index == 0 ? 2.f : 1.f);
        TestEqual(TEXT("Only intended hits use Dog multiplier once"),Test.Player->Combat->Health,GetDefault<USoullikeDemoSettings>()->MaxHealth-ExpectedDamage);
        TestEqual(TEXT("Attack ends in punishable recovery"),Test.Boss->State,ESoullikeBossState::Recovery);
        const float Health = Test.Player->Combat->Health;
        Test.Boss->AdvanceEncounter(.20f);
        TestEqual(TEXT("Recovery cannot deal duplicate damage"),Test.Player->Combat->Health,Health);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoullikeDogDefense,"Soullike.Native.Dog.GrabGuardDodgeAndReset",BossFlags)
bool FSoullikeDogDefense::RunTest(const FString& Parameters)
{
    FBossTestWorld Test;
    Test.Reset();
    Test.Player->Combat->SetGuard(true);
    Test.Boss->StartPattern(ESoullikeDogPattern::BiteAndShakeGrab);
    Test.Boss->AdvanceEncounter(1.30f);
    TestEqual(TEXT("Grab bypasses frontal guard"),Test.Player->Combat->Health,82.f);
    TestEqual(TEXT("Grab briefly locks actions"),Test.Player->Combat->Action,ESoullikeAction::Hit);
    Test.Player->Combat->Advance(.79f);
    TestFalse(TEXT("Cannot cancel grab into healing"),Test.Player->Combat->Request(ESoullikeAction::Heal));
    Test.Player->Combat->Advance(.02f);
    TestTrue(TEXT("Grab hold releases"),Test.Player->Combat->IsIdle());

    Test.Reset();
    Test.Boss->StartPattern(ESoullikeDogPattern::BiteAndShakeGrab);
    Test.Boss->AdvanceEncounter(1.12f);
    Test.Player->Combat->Request(ESoullikeAction::Dodge);
    Test.Player->Combat->Advance(.10f);
    Test.Boss->AdvanceEncounter(.20f);
    TestEqual(TEXT("Dodge avoids grab"),Test.Player->Combat->Health,100.f);
    TestEqual(TEXT("Missed grab does not hold player"),Test.Player->Combat->Action,ESoullikeAction::Dodge);

    FDamageEvent Event;
    Test.Boss->TakeDamage(100000.f,Event,nullptr,Test.Player);
    TestTrue(TEXT("Boss reaches terminal defeat state"),Test.Boss->IsDefeated());
    const float Health = Test.Player->Combat->Health;
    Test.Boss->AdvanceEncounter(5.f);
    TestEqual(TEXT("Defeated boss cannot attack"),Test.Player->Combat->Health,Health);
    TestEqual(TEXT("Corpse ignores damage"),Test.Boss->TakeDamage(1.f,Event,nullptr,Test.Player),0.f);
    Test.Player->AddMovementInput(FVector::ForwardVector,1.f,true);
    Test.Player->LaunchCharacter(FVector(500,0,100),true,true);
    Test.Player->Rest();
    TestTrue(TEXT("Retry clears queued movement input"),Test.Player->GetPendingMovementInputVector().IsNearlyZero());
    TestEqual(TEXT("Retry resets boss health"),Test.Boss->Health,Test.Boss->MaxHealth);
    TestEqual(TEXT("Retry resets boss state"),Test.Boss->State,ESoullikeBossState::Waiting);
    TestEqual(TEXT("Retry restores boss collision"),Test.Boss->GetCapsuleComponent()->GetCollisionEnabled(),ECollisionEnabled::QueryAndPhysics);
    TestEqual(TEXT("Retry restores player resources"),Test.Player->Combat->Health,100.f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoullikeDogGeometry,"Soullike.Native.Dog.RangeCommitAndPlayerSword",BossFlags)
bool FSoullikeDogGeometry::RunTest(const FString& Parameters)
{
    FBossTestWorld Test;
    Test.Reset();
    Test.Boss->StartPattern(ESoullikeDogPattern::PawScratch2Hit);
    FDamageEvent Event;
    Test.Boss->TakeDamage(25.f,Event,nullptr,Test.Player);
    TestEqual(TEXT("Light hits cannot stun-lock the boss"),Test.Boss->State,ESoullikeBossState::Telegraph);
    Test.Player->SetActorLocation(FVector(-150,0,100),false,nullptr,ETeleportType::TeleportPhysics);
    Test.Boss->AdvanceEncounter(1.50f);
    TestEqual(TEXT("Paw attacks do not turn after commitment"),Test.Player->Combat->Health,100.f);

    Test.Reset();
    Test.Boss->StartPattern(ESoullikeDogPattern::BiteAndShakeGrab);
    Test.Player->SetActorLocation(FVector(700,0,100),false,nullptr,ETeleportType::TeleportPhysics);
    Test.Boss->AdvanceEncounter(1.60f);
    TestEqual(TEXT("Out-of-range grab misses"),Test.Player->Combat->Health,100.f);

    Test.Reset();
    Test.Player->Combat->Request(ESoullikeAction::Light);
    Test.Player->Combat->Advance(.30f);
    TestEqual(TEXT("Native sword commit damages boss"),Test.Boss->Health,Test.Boss->MaxHealth-GetDefault<USoullikeDemoSettings>()->LightDamage);

    Test.Reset();
    AActor* Wall = Test.World->SpawnActor<AActor>();
    UBoxComponent* Barrier = NewObject<UBoxComponent>(Wall);
    Wall->SetRootComponent(Barrier);
    Barrier->SetBoxExtent(FVector(5,200,200));
    Barrier->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Barrier->SetCollisionResponseToAllChannels(ECR_Ignore);
    Barrier->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Barrier->RegisterComponent();
    Wall->SetActorLocation(FVector(75,0,100));
    Test.Player->Combat->Request(ESoullikeAction::Light);
    Test.Player->Combat->Advance(.30f);
    TestEqual(TEXT("Sword cannot damage through a wall"),Test.Boss->Health,Test.Boss->MaxHealth);
    Test.Boss->StartPattern(ESoullikeDogPattern::PawScratch2Hit);
    Test.Boss->AdvanceEncounter(1.50f);
    TestEqual(TEXT("Boss cannot hit through a wall"),Test.Player->Combat->Health,100.f);
    Wall->Destroy();
    Test.Player->Combat->ReceiveHit(100000.f,false);
    Test.Boss->AdvanceEncounter(.10f);
    TestEqual(TEXT("Boss stops attacking a dead player"),Test.Boss->State,ESoullikeBossState::Waiting);
    TestFalse(TEXT("Dead player cannot restart a pattern"),Test.Boss->StartPattern(ESoullikeDogPattern::PawScratch2Hit));
    return true;
}
#endif
