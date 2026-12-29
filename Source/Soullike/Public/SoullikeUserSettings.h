#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "SoullikeUserSettings.generated.h"

/** Local player preferences, independent of campaign SaveGame data. */
UCLASS(Config=GameUserSettings)
class SOULLIKE_API USoullikeUserSettings : public UGameUserSettings
{
    GENERATED_BODY()
public:
    virtual void SetToDefaults() override;
    virtual void LoadSettings(bool bForceReload = false) override;
    void SanitizePreferences();
    UPROPERTY(Config, VisibleAnywhere, Category="Options") float MouseSensitivity = 1.f;
    UPROPERTY(Config, VisibleAnywhere, Category="Options") float MasterVolume = 1.f;
    UPROPERTY(Config, VisibleAnywhere, Category="Options") bool bHasSavedPreferences = false;
};
