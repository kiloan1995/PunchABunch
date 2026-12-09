// Copyright Punch A Bunch.
#include "UI/PABOptionsWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Core/PABGameUserSettings.h"
#include "FX/PABAudio.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
	const float FrameLimits[] = { 30.f, 60.f, 90.f, 120.f, 144.f, 165.f, 240.f, 0.f };
	const EWindowMode::Type WindowModes[] = { EWindowMode::Fullscreen, EWindowMode::WindowedFullscreen, EWindowMode::Windowed };

	FString Percent(float V)
	{
		return FString::Printf(TEXT("%d%%"), FMath::RoundToInt(V * 100.f));
	}
}

bool UPABOptionsWidget::Initialize()
{
	const bool bResult = Super::Initialize();
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		Build();
	}
	return bResult;
}

UWidget* UPABOptionsWidget::Row(const FString& Label, UWidget* Control)
{
	UHorizontalBox* H = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	H->AddChildToHorizontalBox(PABUI::Sized(WidgetTree, PABUI::Text(WidgetTree, Label, 18, PABUI::Ink), 210.f))->SetVerticalAlignment(VAlign_Center);
	H->AddChildToHorizontalBox(Control)->SetVerticalAlignment(VAlign_Center);
	return H;
}

void UPABOptionsWidget::Build()
{
	UWidgetTree* T = WidgetTree;
	UBorder* Panel = PABUI::Panel(T, PABUI::Parchment, 26.f, 26.f);
	T->RootWidget = Panel;
	UVerticalBox* V = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Panel->SetContent(V);

	V->AddChildToVerticalBox(PABUI::Text(T, TEXT("Options"), 36, PABUI::Gold, true))->SetHorizontalAlignment(HAlign_Center);

	// Tabs
	UHorizontalBox* Tabs = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	TabGraphics = UPABButton::Make(T, TEXT("Graphics"), 20, PABUI::ButtonBlue, [this]() { ShowTab(0); });
	TabAudio = UPABButton::Make(T, TEXT("Audio"), 20, PABUI::ButtonBlue, [this]() { ShowTab(1); });
	Tabs->AddChildToHorizontalBox(PABUI::Sized(T, TabGraphics, 200.f))->SetPadding(FMargin(4.f));
	Tabs->AddChildToHorizontalBox(PABUI::Sized(T, TabAudio, 200.f))->SetPadding(FMargin(4.f));
	V->AddChildToVerticalBox(Tabs)->SetHorizontalAlignment(HAlign_Center);
	V->AddChildToVerticalBox(PABUI::Spacer(T, 10.f));

	Pages = T->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass());
	V->AddChildToVerticalBox(PABUI::Sized(T, Pages, 620.f));

	// ---------------- Graphics ----------------
	UVerticalBox* G = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	WindowMode = FPABSelector::Make(T, { TEXT("Fullscreen"), TEXT("Borderless"), TEXT("Windowed") }, 0, 230.f, nullptr);
	Resolution = FPABSelector::Make(T, { TEXT("-") }, 0, 230.f, nullptr);
	Quality = FPABSelector::Make(T, { TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Epic"), TEXT("Cinematic") }, 3, 230.f, nullptr);
	VSync = FPABSelector::Make(T, { TEXT("Off"), TEXT("On") }, 0, 230.f, nullptr);
	FrameLimit = FPABSelector::Make(T, { TEXT("30"), TEXT("60"), TEXT("90"), TEXT("120"), TEXT("144"), TEXT("165"), TEXT("240"), TEXT("Unlimited") }, 7, 230.f, nullptr);
	G->AddChildToVerticalBox(Row(TEXT("Window mode"), WindowMode->Root))->SetPadding(FMargin(0, 4));
	G->AddChildToVerticalBox(Row(TEXT("Resolution"), Resolution->Root))->SetPadding(FMargin(0, 4));
	G->AddChildToVerticalBox(Row(TEXT("Quality"), Quality->Root))->SetPadding(FMargin(0, 4));
	G->AddChildToVerticalBox(Row(TEXT("V-Sync"), VSync->Root))->SetPadding(FMargin(0, 4));
	G->AddChildToVerticalBox(Row(TEXT("Frame limit"), FrameLimit->Root))->SetPadding(FMargin(0, 4));
	UHorizontalBox* GButtons = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	GButtons->AddChildToHorizontalBox(PABUI::Sized(T, UPABButton::Make(T, TEXT("Apply"), 20, PABUI::ButtonGreen, [this]() { ApplyGraphics(); }), 200.f))->SetPadding(FMargin(4.f));
	GButtons->AddChildToHorizontalBox(PABUI::Sized(T, UPABButton::Make(T, TEXT("Reset to defaults"), 18, PABUI::ButtonPurple, [this]() { ResetDefaults(); }), 240.f))->SetPadding(FMargin(4.f));
	G->AddChildToVerticalBox(GButtons)->SetPadding(FMargin(0, 14, 0, 0));
	Pages->AddChild(G);

	// ---------------- Audio ----------------
	UVerticalBox* A = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	auto VolumeRow = [this, T, A](const FString& Label, TObjectPtr<UPABSlider>& OutSlider, TObjectPtr<UTextBlock>& OutValue, TFunction<void(float)> OnChange)
	{
		UHorizontalBox* H = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		OutSlider = UPABSlider::Make(T, 1.f, MoveTemp(OnChange));
		OutValue = PABUI::Text(T, TEXT("100%"), 18, PABUI::Gold);
		H->AddChildToHorizontalBox(PABUI::Sized(T, OutSlider, 300.f, 32.f))->SetVerticalAlignment(VAlign_Center);
		H->AddChildToHorizontalBox(PABUI::Sized(T, OutValue, 70.f))->SetPadding(FMargin(12.f, 0.f, 0.f, 0.f));
		A->AddChildToVerticalBox(Row(Label, H))->SetPadding(FMargin(0, 8));
	};
	VolumeRow(TEXT("Master"), MasterSlider, MasterValue, [this](float V)
	{
		if (UPABGameUserSettings* S = UPABGameUserSettings::Get()) { S->MasterVolume = V; S->ApplyAudio(this); }
		MasterValue->SetText(FText::FromString(Percent(V)));
	});
	VolumeRow(TEXT("Music"), MusicSlider, MusicValue, [this](float V)
	{
		if (UPABGameUserSettings* S = UPABGameUserSettings::Get()) { S->MusicVolume = V; S->ApplyAudio(this); }
		MusicValue->SetText(FText::FromString(Percent(V)));
	});
	VolumeRow(TEXT("Effects"), SfxSlider, SfxValue, [this](float V)
	{
		if (UPABGameUserSettings* S = UPABGameUserSettings::Get()) { S->SfxVolume = V; }
		SfxValue->SetText(FText::FromString(Percent(V)));
		const float Now = GetWorld() ? GetWorld()->GetRealTimeSeconds() : 0.f;
		if (Now - LastSfxPreview > 0.25f)
		{
			LastSfxPreview = Now;
			PABAudio::Play(this, EPABSfx::Hit, 1.f, 0.f); // preview at the new volume
		}
	});
	A->AddChildToVerticalBox(PABUI::Text(T, TEXT("Volumes apply immediately."), 14, PABUI::InkSoft))->SetPadding(FMargin(0, 10, 0, 0));
	Pages->AddChild(A);

	Status = PABUI::Text(T, TEXT(""), 15, PABUI::Gold);
	V->AddChildToVerticalBox(Status)->SetHorizontalAlignment(HAlign_Center);
	V->AddChildToVerticalBox(PABUI::Spacer(T, 8.f));
	V->AddChildToVerticalBox(PABUI::Sized(T, UPABButton::Make(T, TEXT("Back"), 20, PABUI::WaxRed, [this]()
	{
		if (UPABGameUserSettings* S = UPABGameUserSettings::Get())
		{
			S->SaveSettings();
		}
		if (OnBack) { OnBack(); }
	}), 240.f))->SetHorizontalAlignment(HAlign_Center);

	int32 StartTab = 0;
	FParse::Value(FCommandLine::Get(), TEXT("PABOptionsTab="), StartTab); // test helper
	ShowTab(FMath::Clamp(StartTab, 0, 1));
	Refresh();
}

void UPABOptionsWidget::ShowTab(int32 Tab)
{
	Pages->SetActiveWidgetIndex(Tab);
	TabGraphics->SetStyle(PABUI::ButtonStyle(Tab == 0 ? PABUI::ButtonPurple : FLinearColor(0.12f, 0.1f, 0.3f, 1.f)));
	TabAudio->SetStyle(PABUI::ButtonStyle(Tab == 1 ? PABUI::ButtonPurple : FLinearColor(0.12f, 0.1f, 0.3f, 1.f)));
	Status->SetText(FText::GetEmpty());
}

void UPABOptionsWidget::Refresh()
{
	UPABGameUserSettings* S = UPABGameUserSettings::Get();
	if (!S)
	{
		return;
	}

	// Resolutions
	Resolutions.Reset();
	UKismetSystemLibrary::GetSupportedFullscreenResolutions(Resolutions);
	const FIntPoint Current = S->GetScreenResolution();
	Resolutions.AddUnique(Current);
	Resolutions.Sort([](const FIntPoint& A, const FIntPoint& B) { return A.X != B.X ? A.X < B.X : A.Y < B.Y; });
	TArray<FString> ResNames;
	int32 ResIndex = 0;
	for (int32 i = 0; i < Resolutions.Num(); ++i)
	{
		ResNames.Add(FString::Printf(TEXT("%d x %d"), Resolutions[i].X, Resolutions[i].Y));
		if (Resolutions[i] == Current)
		{
			ResIndex = i;
		}
	}
	Resolution->Options = ResNames;
	Resolution->SetIndex(ResIndex, false);

	const EWindowMode::Type Mode = S->GetFullscreenMode();
	WindowMode->SetIndex(Mode == EWindowMode::Fullscreen ? 0 : (Mode == EWindowMode::WindowedFullscreen ? 1 : 2), false);
	const int32 Level = S->GetOverallScalabilityLevel();
	Quality->SetIndex(Level < 0 ? 3 : FMath::Clamp(Level, 0, 4), false);
	VSync->SetIndex(S->IsVSyncEnabled() ? 1 : 0, false);
	const float Limit = S->GetFrameRateLimit();
	int32 LimitIndex = UE_ARRAY_COUNT(FrameLimits) - 1;
	for (int32 i = 0; i < UE_ARRAY_COUNT(FrameLimits); ++i)
	{
		if (FMath::IsNearlyEqual(FrameLimits[i], Limit, 1.f))
		{
			LimitIndex = i;
		}
	}
	FrameLimit->SetIndex(LimitIndex, false);

	MasterSlider->SetValue(S->MasterVolume);
	MusicSlider->SetValue(S->MusicVolume);
	SfxSlider->SetValue(S->SfxVolume);
	MasterValue->SetText(FText::FromString(Percent(S->MasterVolume)));
	MusicValue->SetText(FText::FromString(Percent(S->MusicVolume)));
	SfxValue->SetText(FText::FromString(Percent(S->SfxVolume)));
	Status->SetText(FText::GetEmpty());
}

void UPABOptionsWidget::ApplyGraphics()
{
	UPABGameUserSettings* S = UPABGameUserSettings::Get();
	if (!S)
	{
		return;
	}
	S->SetFullscreenMode(WindowModes[FMath::Clamp(WindowMode->Index, 0, 2)]);
	if (Resolutions.IsValidIndex(Resolution->Index))
	{
		S->SetScreenResolution(Resolutions[Resolution->Index]);
	}
	S->SetOverallScalabilityLevel(Quality->Index);
	S->SetVSyncEnabled(VSync->Index == 1);
	S->SetFrameRateLimit(FrameLimits[FMath::Clamp(FrameLimit->Index, 0, (int32)UE_ARRAY_COUNT(FrameLimits) - 1)]);
	S->ApplySettings(false);
	S->SaveSettings();
	Status->SetText(FText::FromString(TEXT("Applied and saved!")));
}

void UPABOptionsWidget::ResetDefaults()
{
	UPABGameUserSettings* S = UPABGameUserSettings::Get();
	if (!S)
	{
		return;
	}
	S->SetToDefaults();
	S->ApplySettings(false);
	S->ApplyAudio(this);
	S->SaveSettings();
	Refresh();
	Status->SetText(FText::FromString(TEXT("Defaults restored.")));
}
