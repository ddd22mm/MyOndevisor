#include "SoullikePlayerController.h"
#include "SoullikeUserSettings.h"
#include "SoullikeDemoCharacter.h"
#include "SoullikeRoyalTomb.h"
#include "AudioDevice.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerInput.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/SWindow.h"

namespace PauseStyle
{
    const FLinearColor Ink(.025f,.032f,.035f,.98f),Gold(.75f,.62f,.39f),Paper(.91f,.88f,.79f);
    static FSlateFontInfo Font(int32 Size)
    {
        return FSlateFontInfo(FPaths::EngineContentDir()/TEXT("Slate/Fonts/DroidSansFallback.ttf"),Size);
    }
    static USoullikeUserSettings* Settings()
    {
        return GEngine?Cast<USoullikeUserSettings>(GEngine->GetGameUserSettings()):nullptr;
    }
}

class SSoullikePauseMenu : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SSoullikePauseMenu) {} SLATE_ARGUMENT(TWeakObjectPtr<ASoullikePlayerController>,Owner) SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        Owner=Args._Owner;
        ChildSlot
        [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0,0,0,.68f)).Padding(24)
            .HAlign(HAlign_Center).VAlign(VAlign_Center)
            [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(PauseStyle::Gold).Padding(1)
                [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(PauseStyle::Ink).Padding(38)
                    [SAssignNew(Panel,SBox).WidthOverride(440)]]]];
        ShowMain();
    }
    virtual bool SupportsKeyboardFocus() const override { return true; }
    virtual FReply OnPreviewKeyDown(const FGeometry&,const FKeyEvent& Event) override
    {
        if(Event.GetKey()==EKeys::Escape)
        {
            if(Owner.IsValid()) { if(Screen==TEXT("Main"))Owner->ResumeGame();else ShowMain(); }
            return FReply::Handled();
        }
        return FReply::Unhandled();
    }
    FString Screen=TEXT("Main");
    void ShowMain()
    {
        Screen=TEXT("Main");
        auto Items=SNew(SVerticalBox);
        Heading(Items,TEXT("일시정지"),ASoullikeRoyalTomb::IsRoyalTomb(Owner->GetWorld())?TEXT("왕릉군"):TEXT("전투 시험장"));
        Button(Items,TEXT("재개"),[this]{if(Owner.IsValid())Owner->ResumeGame();});
        Button(Items,TEXT("설정"),[this]{ShowSettings();});
        Button(Items,TEXT("게임 종료"),[this]{ShowQuit();});
        Caption(Items,TEXT("Esc  재개  ·  마우스 또는 Tab / Enter로 선택"));
        Panel->SetContent(Items);
    }
    void ShowSettings()
    {
        Screen=TEXT("Settings");
        const auto* Saved=PauseStyle::Settings();
        Volume=Saved?Saved->MasterVolume:1.f;
        Sensitivity=Saved?Saved->MouseSensitivity:1.f;
        bBorderless=Saved && Saved->GetFullscreenMode()!=EWindowMode::Windowed;
        bVSync=Saved && Saved->IsVSyncEnabled();
        Status=TEXT("적용한 설정은 다음 실행에도 유지됩니다.");
        auto Items=SNew(SVerticalBox);
        Heading(Items,TEXT("설정"),TEXT("화면 · 소리 · 조작"));
        Items->AddSlot().AutoHeight().Padding(0,0,0,6)[SNew(STextBlock).Font(PauseStyle::Font(17)).ColorAndOpacity(PauseStyle::Paper)
            .Text_Lambda([this]{return FText::FromString(FString::Printf(TEXT("전체 음량  %d%%"),FMath::RoundToInt(Volume*100)));})];
        Items->AddSlot().AutoHeight().Padding(0,0,0,24)[SNew(SSlider).Value(Volume).StepSize(.05f).OnValueChanged_Lambda([this](float V){Volume=V;})];
        Items->AddSlot().AutoHeight().Padding(0,0,0,6)[SNew(STextBlock).Font(PauseStyle::Font(17)).ColorAndOpacity(PauseStyle::Paper)
            .Text_Lambda([this]{return FText::FromString(FString::Printf(TEXT("마우스 감도  %.2fx"),Sensitivity));})];
        Items->AddSlot().AutoHeight().Padding(0,0,0,24)[SNew(SSlider).Value((Sensitivity-.2f)/1.8f).StepSize(.025f)
            .OnValueChanged_Lambda([this](float V){Sensitivity=.2f+V*1.8f;})];
        Check(Items,TEXT("테두리 없는 전체 화면"),bBorderless,[this](bool V){bBorderless=V;});
        Check(Items,TEXT("수직 동기화"),bVSync,[this](bool V){bVSync=V;});
        Caption(Items,TEXT("F 점프 · Space 회피/질주 등 조작키는 고정입니다."));
        Button(Items,TEXT("적용"),[this]
        {
            if(Owner.IsValid())Owner->ApplyMenuOptions(Volume,Sensitivity,bBorderless,bVSync);
            Status=TEXT("설정을 저장했습니다.");
        });
        Button(Items,TEXT("뒤로"),[this]{ShowMain();});
        Items->AddSlot().AutoHeight().Padding(0,14,0,0)[SNew(STextBlock).Font(PauseStyle::Font(13)).ColorAndOpacity(PauseStyle::Gold).AutoWrapText(true)
            .Text_Lambda([this]{return FText::FromString(Status);})];
        Panel->SetContent(Items);
    }
    void ShowQuit()
    {
        Screen=TEXT("Quit");
        auto Items=SNew(SVerticalBox);
        Heading(Items,TEXT("게임 종료"),TEXT("게임을 종료하시겠습니까?"));
        Caption(Items,TEXT("현재 플레이 진행은 저장되지 않습니다."));
        Button(Items,TEXT("종료"),[this]{if(Owner.IsValid())Owner->QuitToDesktop();});
        Button(Items,TEXT("취소"),[this]{ShowMain();});
        Panel->SetContent(Items);
    }
private:
    void Heading(TSharedRef<SVerticalBox> Items,const TCHAR* Title,const TCHAR* Subtitle)
    {
        Items->AddSlot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Title)).Font(PauseStyle::Font(32)).ColorAndOpacity(PauseStyle::Paper)];
        Items->AddSlot().AutoHeight().Padding(0,7,0,28)[SNew(STextBlock).Text(FText::FromString(Subtitle)).Font(PauseStyle::Font(14)).ColorAndOpacity(PauseStyle::Gold)];
    }
    void Caption(TSharedRef<SVerticalBox> Items,const TCHAR* Text)
    {
        Items->AddSlot().AutoHeight().Padding(0,16,0,18)[SNew(STextBlock).Text(FText::FromString(Text)).Font(PauseStyle::Font(13)).ColorAndOpacity(PauseStyle::Gold).AutoWrapText(true)];
    }
    void Button(TSharedRef<SVerticalBox> Items,const TCHAR* Text,TFunction<void()> Action)
    {
        Items->AddSlot().AutoHeight().Padding(0,4)
        [SNew(SBox).HeightOverride(51)
            [SNew(SButton).ContentPadding(FMargin(18,9)).HAlign(HAlign_Left).ButtonColorAndOpacity(FLinearColor(.14f,.16f,.16f,1))
                .OnClicked_Lambda([Action]{Action();return FReply::Handled();})
                [SNew(STextBlock).Text(FText::FromString(Text)).Font(PauseStyle::Font(19)).ColorAndOpacity(PauseStyle::Paper)]]];
    }
    void Check(TSharedRef<SVerticalBox> Items,const TCHAR* Text,bool Value,TFunction<void(bool)> Change)
    {
        Items->AddSlot().AutoHeight().Padding(0,0,0,18)
        [SNew(SCheckBox).IsChecked(Value?ECheckBoxState::Checked:ECheckBoxState::Unchecked)
            .OnCheckStateChanged_Lambda([Change](ECheckBoxState V){Change(V==ECheckBoxState::Checked);})
            [SNew(STextBlock).Text(FText::FromString(Text)).Font(PauseStyle::Font(17)).ColorAndOpacity(PauseStyle::Paper)]];
    }
    TWeakObjectPtr<ASoullikePlayerController> Owner;
    TSharedPtr<SBox> Panel;
    float Volume=1.f,Sensitivity=1.f;
    bool bBorderless=false,bVSync=false;
    FString Status;
};

void ASoullikePlayerController::BeginPlay()
{
    Super::BeginPlay();
    if(auto* S=PauseStyle::Settings())
        if(GEngine && GEngine->GameViewport)
            if(const auto Window=GEngine->GameViewport->GetWindow())S->SetFullscreenMode(Window->GetWindowMode());
    ApplyAudioPreferences();
}
void ASoullikePlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindKey(EKeys::Escape,IE_Pressed,this,&ASoullikePlayerController::TogglePauseMenu).bExecuteWhenPaused=true;
}
void ASoullikePlayerController::TogglePauseMenu()
{
    if(bPauseMenuOpen){ResumeGame();return;}
    if(!IsLocalController() || !GEngine || !GEngine->GameViewport || !FSlateApplication::IsInitialized())return;
    if(!SetPause(true))return;
    if(auto* DemoPawn=Cast<ASoullikeDemoCharacter>(GetPawn()))DemoPawn->ReleaseHeldInputs();
    if(PlayerInput)PlayerInput->FlushPressedKeys();
    bPauseMenuOpen=true;
    SAssignNew(PauseMenu,SSoullikePauseMenu).Owner(this);
    GEngine->GameViewport->AddViewportWidgetContent(PauseMenu.ToSharedRef(),100);
    bShowMouseCursor=true;
    SetInputMode(FInputModeUIOnly().SetWidgetToFocus(PauseMenu).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    FSlateApplication::Get().SetKeyboardFocus(PauseMenu,EFocusCause::SetDirectly);
    UE_LOG(LogTemp,Display,TEXT("SoullikePause: Main; world paused"));
}
void ASoullikePlayerController::ResumeGame()
{
    if(!bPauseMenuOpen)return;
    if(PauseMenu.IsValid() && GEngine && GEngine->GameViewport)GEngine->GameViewport->RemoveViewportWidgetContent(PauseMenu.ToSharedRef());
    PauseMenu.Reset();bPauseMenuOpen=false;
    if(PlayerInput)PlayerInput->FlushPressedKeys();
    if(auto* DemoPawn=Cast<ASoullikeDemoCharacter>(GetPawn()))DemoPawn->ReleaseHeldInputs();
    bShowMouseCursor=false;
    SetInputMode(FInputModeGameOnly());
    if(FSlateApplication::IsInitialized())FSlateApplication::Get().SetAllUserFocusToGameViewport(EFocusCause::SetDirectly);
    SetPause(false);
    UE_LOG(LogTemp,Display,TEXT("SoullikePause: resumed"));
}
void ASoullikePlayerController::OpenSettings(){if(PauseMenu.IsValid())PauseMenu->ShowSettings();}
void ASoullikePlayerController::OpenQuitConfirmation(){if(PauseMenu.IsValid())PauseMenu->ShowQuit();}
void ASoullikePlayerController::BackToPauseMenu(){if(PauseMenu.IsValid())PauseMenu->ShowMain();}
FString ASoullikePlayerController::GetMenuScreen()const{return PauseMenu.IsValid()?PauseMenu->Screen:TEXT("Closed");}
float ASoullikePlayerController::GetMouseSensitivity()const{const auto* S=PauseStyle::Settings();return S?S->MouseSensitivity:1.f;}
float ASoullikePlayerController::GetMasterVolume()const{const auto* S=PauseStyle::Settings();return S?S->MasterVolume:1.f;}
void ASoullikePlayerController::ApplyAudioPreferences()
{
    if(auto Device=GetWorld()->GetAudioDevice())Device->SetTransientPrimaryVolume(GetMasterVolume());
}
void ASoullikePlayerController::ApplyMenuOptions(float Volume,float Sensitivity,bool bBorderless,bool bVSync)
{
    if(auto* S=PauseStyle::Settings())
    {
        S->MasterVolume=Volume;S->MouseSensitivity=Sensitivity;S->SanitizePreferences();
        S->bHasSavedPreferences=true;
        S->SetFullscreenMode(bBorderless?EWindowMode::WindowedFullscreen:EWindowMode::Windowed);
        S->SetVSyncEnabled(bVSync);
        S->ApplySettings(false);S->ConfirmVideoMode();S->SaveSettings();ApplyAudioPreferences();
        UE_LOG(LogTemp,Display,TEXT("SoullikePause: options saved; volume %.2f, mouse %.2f, borderless %d, vsync %d"),S->MasterVolume,S->MouseSensitivity,bBorderless,bVSync);
    }
}
void ASoullikePlayerController::QuitToDesktop()
{
    UE_LOG(LogTemp,Display,TEXT("SoullikePause: confirmed quit"));
    UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
}
void ASoullikePlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
    if(bPauseMenuOpen)ResumeGame();
    Super::EndPlay(Reason);
}
