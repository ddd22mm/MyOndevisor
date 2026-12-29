#include "SoullikeUserSettings.h"

void USoullikeUserSettings::SetToDefaults()
{
    Super::SetToDefaults();
    MouseSensitivity=1.f;
    MasterVolume=1.f;
    bHasSavedPreferences=false;
    SetFullscreenMode(EWindowMode::Windowed);
    SetScreenResolution(FIntPoint(1600,900));
}
void USoullikeUserSettings::LoadSettings(bool bForceReload)
{
    Super::LoadSettings(bForceReload);
    SanitizePreferences();
}
void USoullikeUserSettings::SanitizePreferences()
{
    MouseSensitivity=FMath::IsFinite(MouseSensitivity)?FMath::Clamp(MouseSensitivity,.2f,2.f):1.f;
    MasterVolume=FMath::IsFinite(MasterVolume)?FMath::Clamp(MasterVolume,0.f,1.f):1.f;
}
