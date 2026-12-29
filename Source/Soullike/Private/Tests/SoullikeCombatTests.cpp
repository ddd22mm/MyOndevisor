#include "Misc/AutomationTest.h"
#include "SoullikeCombatComponent.h"
#include "SoullikeDemoSettings.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace
{
USoullikeCombatComponent* NewCombat()
{
    auto* C = NewObject<USoullikeCombatComponent>();
    C->ResetResources();
    return C;
}
constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoullikeHealCommit,"Soullike.Native.HealCommitAndInterrupt",Flags)
bool FSoullikeHealCommit::RunTest(const FString& Parameters)
{
    auto* C = NewCombat(); C->Health = 30;
    TestTrue(TEXT("Healing starts"),C->Request(ESoullikeAction::Heal));
    C->Advance(.79f);
    TestEqual(TEXT("No early heal"),C->Health,30.f);
    TestEqual(TEXT("No early charge consumption"),C->Heals,3);
    C->ReceiveHit(10,false); C->Advance(.5f);
    TestEqual(TEXT("Interrupted heal consumes nothing"),C->Heals,3);
    TestEqual(TEXT("Interrupted heal grants nothing"),C->Health,20.f);
    C->Request(ESoullikeAction::Heal); C->Advance(.81f);
    TestEqual(TEXT("Commit heals forty percent"),C->Health,60.f);
    TestEqual(TEXT("One charge consumed"),C->Heals,2);
    C->Advance(4.f);
    TestEqual(TEXT("Hitch does not duplicate heal"),C->Heals,2);
    C->Health = 90; C->Request(ESoullikeAction::Heal); C->Advance(2.f);
    TestEqual(TEXT("Cannot over-heal"),C->Health,100.f);
    TestFalse(TEXT("Full-health heal rejected"),C->Request(ESoullikeAction::Heal));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoullikeSwitchLock,"Soullike.Native.SwitchAndRecoveryLocks",Flags)
bool FSoullikeSwitchLock::RunTest(const FString& Parameters)
{
    auto* C = NewCombat();
    C->Request(ESoullikeAction::Light);
    TestFalse(TEXT("Switch cannot cancel attack"),C->Request(ESoullikeAction::SwitchWeapon));
    C->Advance(.61f);
    TestTrue(TEXT("Switch starts after recovery"),C->Request(ESoullikeAction::SwitchWeapon));
    C->Advance(.29f); TestFalse(TEXT("No early switch"),C->bBowEquipped);
    C->Advance(.02f); TestTrue(TEXT("Switch at commit"),C->bBowEquipped);
    TestFalse(TEXT("Cannot attack during switch recovery"),C->Request(ESoullikeAction::Light));
    C->Advance(.2f);
    TestEqual(TEXT("Switch preserved attack resource cost"),C->Stamina,85.f);
    TestEqual(TEXT("Switch does not refill ammo"),C->Arrows,12);
    C->ResetResources(); C->Request(ESoullikeAction::SwitchWeapon); C->Advance(.2f);
    C->ReceiveHit(5,false); C->Advance(.5f);
    TestFalse(TEXT("Interrupted precommit switch leaves sword equipped"),C->bBowEquipped);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoullikeBowCommit,"Soullike.Native.ArrowAtomicCommit",Flags)
bool FSoullikeBowCommit::RunTest(const FString& Parameters)
{
    auto* C = NewCombat(); C->bBowEquipped = true;
    int32 Releases = 0;
    C->OnActionCommitted.AddLambda([&](ESoullikeAction A){ if (A==ESoullikeAction::Shoot) ++Releases; });
    TestTrue(TEXT("Bow uses light input"),C->Request(ESoullikeAction::Light));
    C->Advance(.69f);
    TestEqual(TEXT("No early ammo use"),C->Arrows,12);
    C->ReceiveHit(10,false); C->Advance(.4f);
    TestEqual(TEXT("Interruption has no projectile"),Releases,0);
    TestEqual(TEXT("Interruption has no ammo cost"),C->Arrows,12);
    C->Request(ESoullikeAction::Shoot); C->Advance(.71f);
    TestEqual(TEXT("One projectile"),Releases,1);
    TestEqual(TEXT("One arrow spent"),C->Arrows,11);
    TestEqual(TEXT("Release spends stamina"),C->Stamina,88.f);
    C->Advance(.5f);
    TestEqual(TEXT("Recovery does not release again"),Releases,1);
    C->Arrows=0; TestFalse(TEXT("Empty bow rejected"),C->Request(ESoullikeAction::Shoot));
    C->Arrows=1; C->Stamina=11; TestFalse(TEXT("Insufficient stamina rejected"),C->Request(ESoullikeAction::Shoot));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoullikeDefense,"Soullike.Native.GuardDodgeDeathReset",Flags)
bool FSoullikeDefense::RunTest(const FString& Parameters)
{
    auto* C = NewCombat(); C->SetGuard(true);
    TestEqual(TEXT("Frontal guard damage"),C->ReceiveHit(20,true),9.f);
    TestEqual(TEXT("Guard stamina"),C->Stamina,75.f);
    TestEqual(TEXT("Rear bypasses guard"),C->ReceiveHit(20,false),20.f);
    C->ResetResources(); C->Request(ESoullikeAction::Dodge); C->Advance(.06f);
    TestEqual(TEXT("Dodge window blocks damage"),C->ReceiveHit(20,false),0.f);
    C->Advance(.30f); TestEqual(TEXT("Dodge recovery can be hit"),C->ReceiveHit(20,false),20.f);
    C->Advance(.4f); C->ReceiveHit(1000,false);
    TestEqual(TEXT("Death at zero"),C->Health,0.f);
    TestFalse(TEXT("Dead cannot switch"),C->Request(ESoullikeAction::SwitchWeapon));
    TestFalse(TEXT("Dead cannot heal"),C->Request(ESoullikeAction::Heal));
    C->ResetResources(); TestEqual(TEXT("Checkpoint reset restores health"),C->Health,100.f);
    TestTrue(TEXT("Checkpoint reset restores idle"),C->IsIdle());
    C->Stamina=20; C->Advance(-10); TestEqual(TEXT("Negative dt ignored"),C->Stamina,20.f);
    C->SetGuard(true); C->Stamina=5; C->ReceiveHit(20,true);
    TestEqual(TEXT("Guard break locks actions"),C->Action,ESoullikeAction::Hit);
    C->Advance(.89f); TestFalse(TEXT("Guard break recovery cannot be canceled"),C->Request(ESoullikeAction::SwitchWeapon));
    C->Advance(.02f); TestTrue(TEXT("Guard break recovers"),C->IsIdle());
    return true;
}
#endif
