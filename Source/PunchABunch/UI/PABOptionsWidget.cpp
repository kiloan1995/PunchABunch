// Copyright Punch A Bunch.
#include "UI/PABOptionsWidget.h"

#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Core/PABGameUserSettings.h"
#include "FX/PABAudio.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UI/PABMenuSubsystem.h"
#include "UI/PABWidgets.h"

namespace
{
	const float FrameLimits[] = { 30.f, 60.f, 90.f, 120.f, 144.f, 165.f, 240.f, 0.f };
	const EWindowMode::Type WindowModes[] = { EWindowMode::Fullscreen, EWindowMode::WindowedFullscreen, EWindowMode::Windowed };
	// Selector order. MSAA is left out: it needs forward shading and we render deferred.
	const EAntiAliasingMethod AAMethods[] = { AAM_None, AAM_FXAA, AAM_TemporalAA, AAM_TSR, AAM_SMAA };
	constexpr int32 NumPresets = 5; // index 5 = Custom
}

void UPABOptionsWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	TabVideo->OnClickedNative.AddWeakLambda(this, [this]() { ShowTab(0); });
	TabQuality->OnClickedNative.AddWeakLambda(this, [this]() { ShowTab(1); });
	TabAudio->OnClickedNative.AddWeakLambda(this, [this]() { ShowTab(2); });
	TabControls->OnClickedNative.AddWeakLambda(this, [this]() { ShowTab(3); });

	// ---------------- Video ----------------
	WindowMode->SetOptions({ TEXT("Fullscreen"), TEXT("Borderless"), TEXT("Windowed") }, 0);
	Resolution->SetOptions({ TEXT("-") }, 0);
	VSync->SetOptions({ TEXT("Off"), TEXT("On") }, 0);
	FrameLimit->SetOptions({ TEXT("30"), TEXT("60"), TEXT("90"), TEXT("120"), TEXT("144"), TEXT("165"), TEXT("240"), TEXT("Unlimited") }, 7);
	AntiAliasing->SetOptions({ TEXT("Off"), TEXT("FXAA"), TEXT("TAA"), TEXT("TSR"), TEXT("SMAA") }, 0);
	AntiAliasing->OnChanged = [this](int32) { UpdateUpsamplingEnabled(); };
	Upsampling->SetOptions({ TEXT("Off"), TEXT("On") }, 1);

	// ---------------- Quality ----------------
	// Preset sets every scalability group; the groups can then be tuned one by one (preset shows Custom).
	const TArray<FString> Levels = { TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Epic"), TEXT("Cinematic") };
	TArray<FString> PresetLevels = Levels;
	PresetLevels.Add(TEXT("Custom"));
	Quality->SetOptions(PresetLevels, 3);
	Quality->OnChanged = [this](int32 Index)
	{
		if (Index < NumPresets)
		{
			MeshQuality->SetIndex(Index);
			TextureQuality->SetIndex(Index);
			ShadingQuality->SetIndex(Index);
			ShadowQuality->SetIndex(Index);
		}
	};
	for (UPABSelector* Group : { MeshQuality.Get(), TextureQuality.Get(), ShadingQuality.Get(), ShadowQuality.Get() })
	{
		Group->SetOptions(Levels, 3);
		Group->OnChanged = [this](int32) { SyncPresetFromGroups(); };
	}

	// ---------------- Audio ----------------
	MasterVolume->OnValueChangedNative.AddWeakLambda(this, [this](float V)
	{
		if (UPABGameUserSettings* S = UPABGameUserSettings::Get()) { S->MasterVolume = V; S->ApplyAudio(this); }
	});
	MusicVolume->OnValueChangedNative.AddWeakLambda(this, [this](float V)
	{
		if (UPABGameUserSettings* S = UPABGameUserSettings::Get()) { S->MusicVolume = V; S->ApplyAudio(this); }
	});
	SfxVolume->OnValueChangedNative.AddWeakLambda(this, [this](float V)
	{
		if (UPABGameUserSettings* S = UPABGameUserSettings::Get()) { S->SfxVolume = V; }
		const float Now = GetWorld() ? GetWorld()->GetRealTimeSeconds() : 0.f;
		if (Now - LastSfxPreview > 0.25f)
		{
			LastSfxPreview = Now;
			PABAudio::Play(this, EPABSfx::Hit, 1.f, 0.f); // preview at the new volume
		}
	});

	// ---------------- Bottom bar ----------------
	BackButton->OnClickedNative.AddWeakLambda(this, [this]()
	{
		if (UPABGameUserSettings* S = UPABGameUserSettings::Get())
		{
			S->SaveSettings();
		}
		if (UPABMenuSubsystem* Menus = GetMenus()) { Menus->PopMenu(); }
	});
	ResetButton->OnClickedNative.AddWeakLambda(this, [this]() { ResetDefaults(); });
	ApplyButton->OnClickedNative.AddWeakLambda(this, [this]() { ApplyGraphics(); });

	int32 StartTab = 0;
	FParse::Value(FCommandLine::Get(), TEXT("PABOptionsTab="), StartTab); // test helper
	ShowTab(FMath::Clamp(StartTab, 0, 3));
	Refresh();
}

void UPABOptionsWidget::ShowTab(int32 Tab)
{
	Pages->SetActiveWidgetIndex(Tab);
	TabVideo->SetKind(Tab == 0 ? EPABButtonKind::Primary : EPABButtonKind::Secondary);
	TabQuality->SetKind(Tab == 1 ? EPABButtonKind::Primary : EPABButtonKind::Secondary);
	TabAudio->SetKind(Tab == 2 ? EPABButtonKind::Primary : EPABButtonKind::Secondary);
	TabControls->SetKind(Tab == 3 ? EPABButtonKind::Primary : EPABButtonKind::Secondary);
	Status->SetText(FText::GetEmpty());
}

void UPABOptionsWidget::Refresh()
{
	UPABGameUserSettings* S = UPABGameUserSettings::Get();
	if (!S)
	{
		return;
	}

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
	Resolution->SetOptions(ResNames, ResIndex);

	const EWindowMode::Type Mode = S->GetFullscreenMode();
	WindowMode->SetIndex(Mode == EWindowMode::Fullscreen ? 0 : (Mode == EWindowMode::WindowedFullscreen ? 1 : 2));
	const int32 Level = S->GetOverallScalabilityLevel();
	MeshQuality->SetIndex(FMath::Clamp(S->GetViewDistanceQuality(), 0, 4));
	TextureQuality->SetIndex(FMath::Clamp(S->GetTextureQuality(), 0, 4));
	ShadingQuality->SetIndex(FMath::Clamp(S->GetShadingQuality(), 0, 4));
	ShadowQuality->SetIndex(FMath::Clamp(S->GetShadowQuality(), 0, 4));
	Quality->SetIndex(Level < 0 ? NumPresets : FMath::Clamp(Level, 0, 4));
	SyncPresetFromGroups();
	VSync->SetIndex(S->IsVSyncEnabled() ? 1 : 0);
	const float Limit = S->GetFrameRateLimit();
	int32 LimitIndex = UE_ARRAY_COUNT(FrameLimits) - 1;
	for (int32 i = 0; i < UE_ARRAY_COUNT(FrameLimits); ++i)
	{
		if (FMath::IsNearlyEqual(FrameLimits[i], Limit, 1.f))
		{
			LimitIndex = i;
		}
	}
	FrameLimit->SetIndex(LimitIndex);
	int32 AAIndex = 0;
	const EAntiAliasingMethod SavedAA = UPABGameUserSettings::SanitizeAntiAliasing(S->AntiAliasingMethod);
	for (int32 i = 0; i < UE_ARRAY_COUNT(AAMethods); ++i)
	{
		if (AAMethods[i] == SavedAA)
		{
			AAIndex = i;
		}
	}
	AntiAliasing->SetIndex(AAIndex);
	Upsampling->SetIndex(S->bTemporalUpsampling ? 1 : 0);
	UpdateUpsamplingEnabled();

	MasterVolume->SetValue(S->MasterVolume);
	MusicVolume->SetValue(S->MusicVolume);
	SfxVolume->SetValue(S->SfxVolume);
	Status->SetText(FText::GetEmpty());
}

void UPABOptionsWidget::SyncPresetFromGroups()
{
	const int32 M = MeshQuality->GetIndex();
	const bool bSame = TextureQuality->GetIndex() == M && ShadingQuality->GetIndex() == M && ShadowQuality->GetIndex() == M;
	if (Quality->GetIndex() < NumPresets && Quality->GetIndex() == M && bSame)
	{
		return; // preset already matches
	}
	// The other groups (effects, GI, ...) still follow the last preset, so equal groups map back to it.
	Quality->SetIndex(bSame ? M : NumPresets);
}

void UPABOptionsWidget::UpdateUpsamplingEnabled()
{
	// Only TAA has an optional upsampling pass: TSR always upsamples, FXAA/SMAA/off never do.
	const bool bTAA = AAMethods[FMath::Clamp(AntiAliasing->GetIndex(), 0, (int32)UE_ARRAY_COUNT(AAMethods) - 1)] == AAM_TemporalAA;
	Upsampling->SetIsEnabled(bTAA); // the Blueprint's disabled look dims it
}

void UPABOptionsWidget::ApplyGraphics()
{
	UPABGameUserSettings* S = UPABGameUserSettings::Get();
	if (!S)
	{
		return;
	}
	S->SetFullscreenMode(WindowModes[FMath::Clamp(WindowMode->GetIndex(), 0, 2)]);
	if (Resolutions.IsValidIndex(Resolution->GetIndex()))
	{
		S->SetScreenResolution(Resolutions[Resolution->GetIndex()]);
	}
	if (Quality->GetIndex() < NumPresets)
	{
		S->SetOverallScalabilityLevel(Quality->GetIndex());
	}
	// The menu shows four groups, but the engine has more. Without this, the hidden ones (Lumen GI and
	// reflections, effects, post, foliage) only changed when the four matched and a preset was applied, so a
	// Custom mix kept the expensive lighting and barely sped up.
	const int32 Mesh = MeshQuality->GetIndex();
	const int32 Shading = ShadingQuality->GetIndex();
	S->SetViewDistanceQuality(Mesh);
	S->SetFoliageQuality(Mesh);
	S->SetTextureQuality(TextureQuality->GetIndex());
	S->SetShadingQuality(Shading);
	S->SetGlobalIlluminationQuality(Shading);
	S->SetReflectionQuality(Shading);
	S->SetPostProcessingQuality(Shading);
	S->SetVisualEffectQuality(Shading);
	S->SetShadowQuality(ShadowQuality->GetIndex());
	S->AntiAliasingMethod = AAMethods[FMath::Clamp(AntiAliasing->GetIndex(), 0, (int32)UE_ARRAY_COUNT(AAMethods) - 1)];
	S->bTemporalUpsampling = Upsampling->GetIndex() == 1;
	S->SetVSyncEnabled(VSync->GetIndex() == 1);
	S->SetFrameRateLimit(FrameLimits[FMath::Clamp(FrameLimit->GetIndex(), 0, (int32)UE_ARRAY_COUNT(FrameLimits) - 1)]);
	S->ApplySettings(false);
	S->SaveSettings();
	Status->SetText(NSLOCTEXT("PAB", "SettingsApplied", "Applied and saved!"));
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
	Status->SetText(NSLOCTEXT("PAB", "SettingsReset", "Defaults restored."));
}
