#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SoullikePlayerController.generated.h"

class SSoullikePauseMenu;

UCLASS()
class SOULLIKE_API ASoullikePlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    UFUNCTION() void TogglePauseMenu();
    UFUNCTION() void ResumeGame();
    UFUNCTION() void OpenSettings();
    UFUNCTION() void OpenQuitConfirmation();
    UFUNCTION() void BackToPauseMenu();
    UFUNCTION() void QuitToDesktop();
    UFUNCTION() void ApplyMenuOptions(float Volume,float Sensitivity,bool bBorderless,bool bVSync);
    UFUNCTION() float GetMouseSensitivity() const;
    UFUNCTION() float GetMasterVolume() const;
    UFUNCTION() FString GetMenuScreen() const;
    UFUNCTION() bool IsPauseMenuOpen() const { return bPauseMenuOpen; }
private:
    void ApplyAudioPreferences();
    TSharedPtr<SSoullikePauseMenu> PauseMenu;
    bool bPauseMenuOpen=false;
};
