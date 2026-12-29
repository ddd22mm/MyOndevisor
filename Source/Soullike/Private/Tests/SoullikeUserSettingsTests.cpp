#include "SoullikeUserSettings.h"
#include "Misc/AutomationTest.h"
#include <limits>

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoullikePreferencesTest,"Soullike.Native.Settings.InvalidPreferencesAreSanitized",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FSoullikePreferencesTest::RunTest(const FString& Parameters)
{
    auto* Settings=NewObject<USoullikeUserSettings>();
    Settings->SetToDefaults();
    TestEqual(TEXT("Default mouse multiplier preserves existing controls"),Settings->MouseSensitivity,1.f);
    TestEqual(TEXT("Default volume"),Settings->MasterVolume,1.f);
    Settings->MouseSensitivity=-10.f;Settings->MasterVolume=10.f;Settings->SanitizePreferences();
    TestEqual(TEXT("Mouse minimum"),Settings->MouseSensitivity,.2f);
    TestEqual(TEXT("Volume maximum"),Settings->MasterVolume,1.f);
    Settings->MouseSensitivity=10.f;Settings->MasterVolume=-10.f;Settings->SanitizePreferences();
    TestEqual(TEXT("Mouse maximum"),Settings->MouseSensitivity,2.f);
    TestEqual(TEXT("Mute lower bound"),Settings->MasterVolume,0.f);
    Settings->MouseSensitivity=std::numeric_limits<float>::quiet_NaN();
    Settings->MasterVolume=std::numeric_limits<float>::infinity();Settings->SanitizePreferences();
    TestEqual(TEXT("Corrupted mouse value recovers"),Settings->MouseSensitivity,1.f);
    TestEqual(TEXT("Corrupted volume recovers"),Settings->MasterVolume,1.f);
    return true;
}
#endif
