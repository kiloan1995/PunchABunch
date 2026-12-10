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
	UHorizontalBoxSlot* LS = H->AddChildToHorizontalBox(PABUI::Text(WidgetTree, Label, 21, PABUI::Ink, true));
	LS->SetVerticalAlignment(VAlign_Center);
	LS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	H->AddChildToHorizontalBox(Control)->SetVerticalAlignment(VAlign_Center);
	return H;
}

void UPABOptionsWidget::Build()
{
	// Layout from Artboard/styles_menu_03 (Settings): plaque, panel with pill tabs over an inset list,
	// and the Back / Reset / Apply buttons below the panel.
	UWidgetTree* T = WidgetTree;
	UVerticalBox* Outer = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	T->RootWidget = Outer;
	Outer->AddChildToVerticalBox(PABUI::Plaque(T, TEXT("Settings"), 48))->SetHorizontalAlignment(HAlign_Center);
	UBorder* Panel = PABUI::Panel(T, 30.f);
	Outer->AddChildToVerticalBox(PABUI::Sized(T, Panel, 760.f))->SetPadding(FMargin(0.f, 2.f, 0.f, 0.f));
	UVerticalBox* V = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Panel->SetContent(V);

	// Tabs
	UHorizontalBox* Tabs = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	TabGraphics = UPABButton::MakeTab(T, TEXT("Video"), 24, [this]() { ShowTab(0); });
	TabAudio = UPABButton::MakeTab(T, TEXT("Audio"), 24, [this]() { ShowTab(1); });
	Tabs->AddChildToHorizontalBox(PABUI::Sized(T, TabGraphics, 170.f, 52.f))->SetPadding(FMargin(4.f, 0.f));
	Tabs->AddChildToHorizontalBox(PABUI::Sized(T, TabAudio, 170.f, 52.f))->SetPadding(FMargin(4.f, 0.f));
	V->AddChildToVerticalBox(Tabs)->SetHorizontalAlignment(HAlign_Center);
	V->AddChildToVerticalBox(PABUI::Spacer(T, 12.f));

	UBorder* List = PABUI::InsetPanel(T, 20.f);
	Pages = T->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass());
	List->SetContent(Pages);
	V->AddChildToVerticalBox(PABUI::Sized(T, List, 0.f, 330.f));

	// ---------------- Video ----------------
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
	Pages->AddChild(G);

	// ---------------- Audio ----------------
	UVerticalBox* A = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	auto VolumeRow = [this, T, A](const FString& Label, TObjectPtr<UPABSlider>& OutSlider, TObjectPtr<UTextBlock>& OutValue, TFunction<void(float)> OnChange)
	{
		UHorizontalBox* H = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		OutSlider = UPABSlider::Make(T, 1.f, MoveTemp(OnChange));
		OutValue = PABUI::Text(T, TEXT("100%"), 21, PABUI::Ink, true);
		OutValue->SetJustification(ETextJustify::Right);
		H->AddChildToHorizontalBox(PABUI::Sized(T, OutSlider->Root, 300.f, 40.f))->SetVerticalAlignment(VAlign_Center);
		UHorizontalBoxSlot* VS = H->AddChildToHorizontalBox(PABUI::Sized(T, OutValue, 72.f));
		VS->SetPadding(FMargin(12.f, 0.f, 0.f, 0.f));
		VS->SetVerticalAlignment(VAlign_Center);
		A->AddChildToVerticalBox(Row(Label, H))->SetPadding(FMargin(0, 8));
	};
	VolumeRow(TEXT("Master volume"), MasterSlider, MasterValue, [this](float V)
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
	A->AddChildToVerticalBox(PABUI::Text(T, TEXT("Volumes apply immediately."), 17, PABUI::InkSoft))->SetPadding(FMargin(0, 10, 0, 0));
	Pages->AddChild(A);

	Status = PABUI::Text(T, TEXT(""), 18, PABUI::Gold, true);
	V->AddChildToVerticalBox(Status)->SetHorizontalAlignment(HAlign_Center);

	// ---------------- Bottom bar: back, reset, apply ----------------
	UHorizontalBox* Bottom = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Bottom->AddChildToHorizontalBox(PABUI::Sized(T, UPABButton::MakeIcon(T, TEXT("T_UI_IconBack"), [this]()
	{
		if (UPABGameUserSettings* S = UPABGameUserSettings::Get())
		{
			S->SaveSettings();
		}
		if (OnBack) { OnBack(); }
	}), 88.f, 88.f))->SetVerticalAlignment(VAlign_Center);
	UHorizontalBoxSlot* Gap = Bottom->AddChildToHorizontalBox(PABUI::Spacer(T, 1.f));
	Gap->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	Bottom->AddChildToHorizontalBox(PABUI::Sized(T, UPABButton::Make(T, TEXT("Reset to Defaults"), 26, EPABButton::Secondary, [this]() { ResetDefaults(); }), 330.f, 94.f))
		->SetVerticalAlignment(VAlign_Center);
	UHorizontalBoxSlot* ApplySlot = Bottom->AddChildToHorizontalBox(PABUI::Sized(T, PABUI::Sparkled(T,
		UPABButton::Make(T, TEXT("Apply"), 34, EPABButton::Primary, [this]() { ApplyGraphics(); }), 42.f), 320.f, 108.f));
	ApplySlot->SetVerticalAlignment(VAlign_Center);
	ApplySlot->SetPadding(FMargin(10.f, 0.f, 0.f, 0.f));
	Outer->AddChildToVerticalBox(PABUI::Sized(T, Bottom, 760.f))->SetPadding(FMargin(0.f, 14.f, 0.f, 0.f));

	int32 StartTab = 0;
	FParse::Value(FCommandLine::Get(), TEXT("PABOptionsTab="), StartTab); // test helper
	ShowTab(FMath::Clamp(StartTab, 0, 1));
	Refresh();
}

void UPABOptionsWidget::ShowTab(int32 Tab)
{
	Pages->SetActiveWidgetIndex(Tab);
	TabGraphics->SetStyle(PABUI::TabStyle(Tab == 0));
	TabAudio->SetStyle(PABUI::TabStyle(Tab == 1));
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

	MasterSlider->SetValueAndFill(S->MasterVolume);
	MusicSlider->SetValueAndFill(S->MusicVolume);
	SfxSlider->SetValueAndFill(S->SfxVolume);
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
