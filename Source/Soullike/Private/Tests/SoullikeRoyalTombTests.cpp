#include "SoullikeRoyalTomb.h"
#include "SoullikeCombatComponent.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoyalTombGroundTest,"Soullike.Native.RoyalTomb.TraversableRitualAxis",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRoyalTombGroundTest::RunTest(const FString& Parameters)
{
    float MaxSlope=0.f;
    for(float X=2400;X<21500;X+=50.f)
    {
        const float A=ASoullikeRoyalTomb::GroundHeight(X,0),B=ASoullikeRoyalTomb::GroundHeight(X+50,0);
        TestTrue(TEXT("Walkable axis stays finite"),FMath::IsFinite(A));
        MaxSlope=FMath::Max(MaxSlope,FMath::Abs(B-A)/50.f);
    }
    TestTrue(TEXT("Main ascent stays below the character walkable angle"),MaxSlope<.4f);
    TestTrue(TEXT("Upper tomb is visibly above the red gate"),ASoullikeRoyalTomb::GroundHeight(21000,0)-ASoullikeRoyalTomb::GroundHeight(2900,0)>1400.f);
    TestTrue(TEXT("Streambed is below the crossing"),ASoullikeRoyalTomb::GroundHeight(1700,0)<-90.f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoyalTombLoadoutTest,"Soullike.Native.RoyalTomb.ChapterOneBowRemainsLocked",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRoyalTombLoadoutTest::RunTest(const FString& Parameters)
{
    auto* Combat=NewObject<USoullikeCombatComponent>();
    Combat->bBowUnlocked=false;
    Combat->ResetResources();
    TestEqual(TEXT("Chapter one never receives development arrows"),Combat->Arrows,0);
    TestFalse(TEXT("Secondary selection cannot unlock a campaign weapon"),Combat->Request(ESoullikeAction::SwitchWeapon));
    TestFalse(TEXT("Locked bow stays unequipped"),Combat->bBowEquipped);
    Combat->bBowUnlocked=true;
    Combat->ResetResources();
    TestTrue(TEXT("Independent combat sandbox retains temporary bow selection"),Combat->Request(ESoullikeAction::SwitchWeapon));
    return true;
}
