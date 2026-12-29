#include "Misc/AutomationTest.h"
#include "SoullikeInputBindings.h"
#include "SoullikeDemoCharacter.h"
#include "SoullikeCombatComponent.h"
#include "Components/InputComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoullikeFixedInputTest,"Soullike.Native.Input.FixedEldenRingKeyboardMouse",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FSoullikeFixedInputTest::RunTest(const FString& Parameters)
{
    auto* Input = NewObject<UInputComponent>();
    GetMutableDefault<ASoullikeDemoCharacter>()->SetupPlayerInputComponent(Input);
    auto Count = [Input](const FKey& Key, EInputEvent Event)
    {
        return Input->KeyBindings.FilterByPredicate([&](const FInputKeyBinding& Binding){ return Binding.Chord.Key==Key && Binding.KeyEvent==Event; }).Num();
    };
    TestEqual(TEXT("F starts jumping"),Count(EKeys::F,IE_Pressed),1);
    TestEqual(TEXT("F release ends jump hold"),Count(EKeys::F,IE_Released),1);
    TestEqual(TEXT("Space press starts roll/sprint decision"),Count(EKeys::SpaceBar,IE_Pressed),1);
    TestEqual(TEXT("Space release commits tap roll/backstep"),Count(EKeys::SpaceBar,IE_Released),1);
    TestEqual(TEXT("Q is lock-on"),Count(EKeys::Q,IE_Pressed),1);
    TestEqual(TEXT("Middle mouse is lock-on"),Count(EKeys::MiddleMouseButton,IE_Pressed),1);
    TestEqual(TEXT("Left click is routed attack"),Count(EKeys::LeftMouseButton,IE_Pressed),1);
    TestEqual(TEXT("Right click is guard"),Count(EKeys::RightMouseButton,IE_Pressed),1);
    TestEqual(TEXT("R is item"),Count(EKeys::R,IE_Pressed),1);
    TestEqual(TEXT("E is interaction/retry"),Count(EKeys::E,IE_Pressed),1);
    TestEqual(TEXT("Right arrow selects primary"),Count(EKeys::Right,IE_Pressed),1);
    TestEqual(TEXT("Left arrow selects secondary"),Count(EKeys::Left,IE_Pressed),1);
    TestEqual(TEXT("Standalone left shift never rolls"),Count(EKeys::LeftShift,IE_Pressed),0);
    TestEqual(TEXT("Standalone right shift never rolls"),Count(EKeys::RightShift,IE_Pressed),0);
    TestEqual(TEXT("Tab never switches weapons"),Count(EKeys::Tab,IE_Pressed),0);
    TestTrue(TEXT("HUD advertises fixed F jump"),FString(FSoullikeInputBindings::MovementHelp()).Contains(TEXT("F Jump")));
    TestTrue(TEXT("HUD advertises shifted heavy attack"),FString(FSoullikeInputBindings::CombatHelp()).Contains(TEXT("Shift+LMB Heavy")));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoullikeSprintResourcesTest,"Soullike.Native.Input.SprintResourcesAndActionLock",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FSoullikeSprintResourcesTest::RunTest(const FString& Parameters)
{
    auto* Combat = NewObject<USoullikeCombatComponent>();
    Combat->ResetResources();
    TestTrue(TEXT("Idle combat sprint spends resource"),Combat->SpendSprintStamina(12.f));
    TestEqual(TEXT("Sprint cost"),Combat->Stamina,88.f);
    Combat->Advance(.5f);
    TestEqual(TEXT("Sprint delays regeneration"),Combat->Stamina,88.f);
    Combat->Request(ESoullikeAction::Light);
    const float Before = Combat->Stamina;
    TestFalse(TEXT("Sprint cannot bypass attack lock"),Combat->SpendSprintStamina(12.f));
    TestEqual(TEXT("Locked sprint spends nothing"),Combat->Stamina,Before);
    Combat->ResetResources(); Combat->Stamina = 5.f;
    TestFalse(TEXT("Exhaustion ends sprint"),Combat->SpendSprintStamina(12.f));
    TestEqual(TEXT("Sprint never makes stamina negative"),Combat->Stamina,0.f);
    TestFalse(TEXT("Negative costs are invalid"),Combat->SpendSprintStamina(-1.f));
    return true;
}
#endif
