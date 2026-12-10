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
	// Selector order. MSAA is left out: it needs forward shading and we render deferred.
	const EAntiAliasingMethod AAMethods[] = { AAM_None, AAM_FXAA, AAM_TemporalAA, AAM_TSR, AAM_SMAA };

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
	UHorizontalBoxSlot* LS = H->AddChildToHorizontalBox(PABUI::Text(WidgetTree, Label, 32, PABUI::Ink, true));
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
	Outer->AddChildToVerticalBox(PABUI::Plaque(T, TEXT("Settings"), 66, nullptr, 720.f, 1.35f))->SetHorizontalAlignment(HAlign_Center);
	UBorder* Panel = PABUI::Panel(T, 36.f);
	Outer->AddChildToVerticalBox(PABUI::Sized(T, Panel, 1320.f))->SetPadding(FMargin(0.f, -6.f, 0.f, 0.f));
	UVerticalBox* V = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Panel->SetContent(V);

	// Tabs
	UHorizontalBox* Tabs = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	TabGraphics = UPABButton::MakeTab(T, TEXT("Video"), 32, [this]() { ShowTab(0); });
	TabQuality = UPABButton::MakeTab(T, TEXT("Quality"), 32, [this]() { ShowTab(1); });
	TabAudio = UPABButton::MakeTab(T, TEXT("Audio"), 32, [this]() { ShowTab(2); });
	Tabs->AddChildToHorizontalBox(PABUI::Sized(T, TabGraphics, 290.f, 84.f))->SetPadding(FMargin(0.f, 0.f, 14.f, 0.f));
	Tabs->AddChildToHorizontalBox(PABUI::Sized(T, TabQuality, 290.f, 84.f))->SetPadding(FMargin(0.f, 0.f, 14.f, 0.f));
	Tabs->AddChildToHorizontalBox(PABUI::Sized(T, TabAudio, 290.f, 84.f))->SetPadding(FMargin(0.f, 0.f, 14.f, 0.f));
	V->AddChildToVerticalBox(Tabs)->SetHorizontalAlignment(HAlign_Left);
	V->AddChildToVerticalBox(PABUI::Spacer(T, 14.f));

	UBorder* List = PABUI::InsetPanel(T, 30.f);
	Pages = T->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass());
	List->SetContent(Pages);
	V->AddChildToVerticalBox(PABUI::Sized(T, List, 0.f, 440.f));

	// ---------------- Video ----------------
	UVerticalBox* G = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	WindowMode = FPABSelector::Make(T, { TEXT("Fullscreen"), TEXT("Borderless"), TEXT("Windowed") }, 0, 400.f, nullptr, 54.f, 28);
	Resolution = FPABSelector::Make(T, { TEXT("-") }, 0, 400.f, nullptr, 54.f, 28);
	VSync = FPABSelector::Make(T, { TEXT("Off"), TEXT("On") }, 0, 400.f, nullptr, 54.f, 28);
	FrameLimit = FPABSelector::Make(T, { TEXT("30"), TEXT("60"), TEXT("90"), TEXT("120"), TEXT("144"), TEXT("165"), TEXT("240"), TEXT("Unlimited") }, 7, 400.f, nullptr, 54.f, 28);
	AntiAliasing = FPABSelector::Make(T, { TEXT("Off"), TEXT("FXAA"), TEXT("TAA"), TEXT("TSR"), TEXT("SMAA") }, 0, 400.f,
		[this](int32) { UpdateUpsamplingEnabled(); }, 54.f, 28);
	Upsampling = FPABSelector::Make(T, { TEXT("Off"), TEXT("On") }, 1, 400.f, nullptr, 54.f, 28);
	G->AddChildToVerticalBox(Row(TEXT("Window mode"), WindowMode->Root))->SetPadding(FMargin(0, 4));
	G->AddChildToVerticalBox(Row(TEXT("Resolution"), Resolution->Root))->SetPadding(FMargin(0, 4));
	G->AddChildToVerticalBox(Row(TEXT("V-Sync"), VSync->Root))->SetPadding(FMargin(0, 4));
	G->AddChildToVerticalBox(Row(TEXT("Frame limit"), FrameLimit->Root))->SetPadding(FMargin(0, 4));
	G->AddChildToVerticalBox(Row(TEXT("Anti-aliasing"), AntiAliasing->Root))->SetPadding(FMargin(0, 4));
	G->AddChildToVerticalBox(Row(TEXT("TAA upsampling"), Upsampling->Root))->SetPadding(FMargin(0, 4));
	Pages->AddChild(G);

	// ---------------- Quality ----------------
	// Preset sets every scalability group; the groups below can then be tuned one by one (preset shows Custom).
	const TArray<FString> Levels = { TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Epic"), TEXT("Cinematic") };
	TArray<FString> PresetLevels = Levels;
	PresetLevels.Add(TEXT("Custom"));
	UVerticalBox* Q = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Quality = FPABSelector::Make(T, PresetLevels, 3, 400.f, [this](int32 Index)
	{
		if (Index < 5)
		{
			MeshQuality->SetIndex(Index, false);
			TextureQuality->SetIndex(Index, false);
			ShadingQuality->SetIndex(Index, false);
			ShadowQuality->SetIndex(Index, false);
		}
	}, 54.f, 28);
	auto OnGroup = [this](int32) { SyncPresetFromGroups(); };
	MeshQuality = FPABSelector::Make(T, Levels, 3, 400.f, OnGroup, 54.f, 28);
	TextureQuality = FPABSelector::Make(T, Levels, 3, 400.f, OnGroup, 54.f, 28);
	ShadingQuality = FPABSelector::Make(T, Levels, 3, 400.f, OnGroup, 54.f, 28);
	ShadowQuality = FPABSelector::Make(T, Levels, 3, 400.f, OnGroup, 54.f, 28);
	Q->AddChildToVerticalBox(Row(TEXT("Overall"), Quality->Root))->SetPadding(FMargin(0, 4));
	Q->AddChildToVerticalBox(Row(TEXT("Mesh quality"), MeshQuality->Root))->SetPadding(FMargin(0, 4));
	Q->AddChildToVerticalBox(Row(TEXT("Texture quality"), TextureQuality->Root))->SetPadding(FMargin(0, 4));
	Q->AddChildToVerticalBox(Row(TEXT("Shading quality"), ShadingQuality->Root))->SetPadding(FMargin(0, 4));
	Q->AddChildToVerticalBox(Row(TEXT("Shadow quality"), ShadowQuality->Root))->SetPadding(FMargin(0, 4));
	Pages->AddChild(Q);

	// ---------------- Audio ----------------
	UVerticalBox* A = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	auto VolumeRow = [this, T, A](const FString& Label, TObjectPtr<UPABSlider>& OutSlider, TObjectPtr<UTextBlock>& OutValue, TFunction<void(float)> OnChange)
	{
		UHorizontalBox* H = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		OutSlider = UPABSlider::Make(T, 1.f, MoveTemp(OnChange));
		OutValue = PABUI::Text(T, TEXT("100%"), 34, PABUI::Ink, true);
		OutValue->SetJustification(ETextJustify::Right);
		H->AddChildToHorizontalBox(PABUI::Sized(T, OutSlider->Root, 560.f, 52.f))->SetVerticalAlignment(VAlign_Center);
		UHorizontalBoxSlot* VS = H->AddChildToHorizontalBox(PABUI::Sized(T, OutValue, 120.f));
		VS->SetPadding(FMargin(12.f, 0.f, 0.f, 0.f));
		VS->SetVerticalAlignment(VAlign_Center);
		A->AddChildToVerticalBox(Row(Label, H))->SetPadding(FMargin(0, 14));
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
	A->AddChildToVerticalBox(PABUI::Text(T, TEXT("Volumes apply immediately."), 26, PABUI::InkSoft))->SetPadding(FMargin(0, 12, 0, 0));
	Pages->AddChild(A);

	Status = PABUI::Text(T, TEXT(""), 26, PABUI::Gold, true);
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
	}, 58.f), 116.f, 116.f))->SetVerticalAlignment(VAlign_Center);
	UHorizontalBoxSlot* Gap = Bottom->AddChildToHorizontalBox(PABUI::Spacer(T, 1.f));
	Gap->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	Bottom->AddChildToHorizontalBox(PABUI::Sized(T, UPABButton::Make(T, TEXT("Reset to Defaults"), 34, EPABButton::Secondary, [this]() { ResetDefaults(); }), 470.f, 116.f))
		->SetVerticalAlignment(VAlign_Center);
	UHorizontalBoxSlot* ApplySlot = Bottom->AddChildToHorizontalBox(PABUI::Sized(T, PABUI::Sparkled(T,
		UPABButton::Make(T, TEXT("Apply"), 42, EPABButton::Primary, [this]() { ApplyGraphics(); }), 56.f), 560.f, 128.f));
	ApplySlot->SetVerticalAlignment(VAlign_Center);
	ApplySlot->SetPadding(FMargin(12.f, 0.f, 0.f, 0.f));
	Outer->AddChildToVerticalBox(PABUI::Sized(T, Bottom, 1320.f))->SetPadding(FMargin(0.f, 10.f, 0.f, 0.f));

	int32 StartTab = 0;
	FParse::Value(FCommandLine::Get(), TEXT("PABOptionsTab="), StartTab); // test helper
	ShowTab(FMath::Clamp(StartTab, 0, 2));
	Refresh();
}

void UPABOptionsWidget::ShowTab(int32 Tab)
{
	Pages->SetActiveWidgetIndex(Tab);
	TabGraphics->SetStyle(PABUI::TabStyle(Tab == 0));
	TabQuality->SetStyle(PABUI::TabStyle(Tab == 1));
	TabAudio->SetStyle(PABUI::TabStyle(Tab == 2));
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
	MeshQuality->SetIndex(FMath::Clamp(S->GetViewDistanceQuality(), 0, 4), false);
	TextureQuality->SetIndex(FMath::Clamp(S->GetTextureQuality(), 0, 4), false);
	ShadingQuality->SetIndex(FMath::Clamp(S->GetShadingQuality(), 0, 4), false);
	ShadowQuality->SetIndex(FMath::Clamp(S->GetShadowQuality(), 0, 4), false);
	Quality->SetIndex(Level < 0 ? 5 : FMath::Clamp(Level, 0, 4), false);
	SyncPresetFromGroups();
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
	int32 AAIndex = 0;
	const EAntiAliasingMethod SavedAA = UPABGameUserSettings::SanitizeAntiAliasing(S->AntiAliasingMethod);
	for (int32 i = 0; i < UE_ARRAY_COUNT(AAMethods); ++i)
	{
		if (AAMethods[i] == SavedAA)
		{
			AAIndex = i;
		}
	}
	AntiAliasing->SetIndex(AAIndex, false);
	Upsampling->SetIndex(S->bTemporalUpsampling ? 1 : 0, false);
	UpdateUpsamplingEnabled();

	MasterSlider->SetValueAndFill(S->MasterVolume);
	MusicSlider->SetValueAndFill(S->MusicVolume);
	SfxSlider->SetValueAndFill(S->SfxVolume);
	MasterValue->SetText(FText::FromString(Percent(S->MasterVolume)));
	MusicValue->SetText(FText::FromString(Percent(S->MusicVolume)));
	SfxValue->SetText(FText::FromString(Percent(S->SfxVolume)));
	Status->SetText(FText::GetEmpty());
}

void UPABOptionsWidget::SyncPresetFromGroups()
{
	const int32 M = MeshQuality->Index;
	const bool bSame = TextureQuality->Index == M && ShadingQuality->Index == M && ShadowQuality->Index == M;
	if (Quality->Index < 5 && Quality->Index == M && bSame)
	{
		return; // preset already matches
	}
	// The other groups (effects, GI, ...) still follow the last preset, so equal groups map back to it.
	Quality->SetIndex(bSame ? M : 5, false);
}

void UPABOptionsWidget::UpdateUpsamplingEnabled()
{
	// Only TAA has an optional upsampling pass: TSR always upsamples, FXAA/SMAA/off never do.
	const bool bTAA = AAMethods[FMath::Clamp(AntiAliasing->Index, 0, (int32)UE_ARRAY_COUNT(AAMethods) - 1)] == AAM_TemporalAA;
	Upsampling->SetEnabled(bTAA);
	Upsampling->Root->SetRenderOpacity(bTAA ? 1.f : 0.4f);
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
	if (Quality->Index < 5)
	{
		S->SetOverallScalabilityLevel(Quality->Index);
	}
	S->SetViewDistanceQuality(MeshQuality->Index);
	S->SetTextureQuality(TextureQuality->Index);
	S->SetShadingQuality(ShadingQuality->Index);
	S->SetShadowQuality(ShadowQuality->Index);
	S->AntiAliasingMethod = AAMethods[FMath::Clamp(AntiAliasing->Index, 0, (int32)UE_ARRAY_COUNT(AAMethods) - 1)];
	S->bTemporalUpsampling = Upsampling->Index == 1;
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
