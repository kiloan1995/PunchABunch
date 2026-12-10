// Copyright Punch A Bunch.
#include "Core/PABGameUserSettings.h"

#include "AudioDevice.h"
#include "Core/PABGameInstance.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

namespace
{
	const TCHAR* RendererSettingsSection = TEXT("/Script/Engine.RendererSettings");

	/** The project's AA settings from DefaultEngine.ini (not the live cvars, which carry the player's choice). */
	void ReadProjectAntiAliasing(TEnumAsByte<EAntiAliasingMethod>& OutMethod, bool& bOutUpsampling)
	{
		int32 Method = AAM_TSR; // engine default
		bOutUpsampling = true;
		if (GConfig)
		{
			GConfig->GetInt(RendererSettingsSection, TEXT("r.AntiAliasingMethod"), Method, GEngineIni);
			GConfig->GetBool(RendererSettingsSection, TEXT("r.TemporalAA.Upsampling"), bOutUpsampling, GEngineIni);
		}
		OutMethod = UPABGameUserSettings::SanitizeAntiAliasing(Method);
	}

	void SetCVarInt(const TCHAR* Name, int32 Value)
	{
		if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			Var->Set(Value, ECVF_SetByGameSetting);
		}
	}
}

EAntiAliasingMethod UPABGameUserSettings::SanitizeAntiAliasing(int32 Method)
{
	if (Method < 0 || Method >= AAM_MAX || Method == AAM_MSAA)
	{
		return AAM_TemporalAA;
	}
	return static_cast<EAntiAliasingMethod>(Method);
}

UPABGameUserSettings* UPABGameUserSettings::Get()
{
	return GEngine ? Cast<UPABGameUserSettings>(GEngine->GetGameUserSettings()) : nullptr;
}

UPABGameUserSettings::UPABGameUserSettings(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// The base constructor runs its own SetToDefaults (no virtual dispatch yet), so set these here too.
	FrameRateLimit = DefaultFrameRateLimit;
	ReadProjectAntiAliasing(AntiAliasingMethod, bTemporalUpsampling);
}

void UPABGameUserSettings::SetToDefaults()
{
	Super::SetToDefaults();
	FrameRateLimit = DefaultFrameRateLimit;
	ReadProjectAntiAliasing(AntiAliasingMethod, bTemporalUpsampling);
	MasterVolume = 1.f;
	MusicVolume = 0.6f;
	SfxVolume = 0.9f;
	if (KeyBindings.Num() > 0)
	{
		KeyBindings.Reset();
		OnKeyBindingsChanged.Broadcast();
	}
}

FSimpleMulticastDelegate UPABGameUserSettings::OnKeyBindingsChanged;

FKey UPABGameUserSettings::GetDefaultKey(EPABKeyAction Action)
{
	switch (Action)
	{
	case EPABKeyAction::Fly:        return EKeys::W;
	case EPABKeyAction::SparkBurst: return EKeys::SpaceBar;
	case EPABKeyAction::Gadget:     return EKeys::LeftMouseButton;
	case EPABKeyAction::GadgetAlt:  return EKeys::RightMouseButton;
	case EPABKeyAction::Scoreboard: return EKeys::Tab;
	case EPABKeyAction::StartMatch: return EKeys::Enter;
	default:                        return EKeys::Invalid;
	}
}

FKey UPABGameUserSettings::GetKey(EPABKeyAction Action) const
{
	const FPABKeyBinding* Binding = KeyBindings.FindByPredicate([Action](const FPABKeyBinding& B) { return B.Action == Action; });
	return Binding && Binding->Key.IsValid() ? Binding->Key : GetDefaultKey(Action);
}

void UPABGameUserSettings::StoreKey(EPABKeyAction Action, const FKey& Key)
{
	if (FPABKeyBinding* Binding = KeyBindings.FindByPredicate([Action](const FPABKeyBinding& B) { return B.Action == Action; }))
	{
		Binding->Key = Key;
	}
	else
	{
		KeyBindings.Add({ Action, Key });
	}
}

void UPABGameUserSettings::SetKey(EPABKeyAction Action, const FKey& Key)
{
	const FKey Old = GetKey(Action);
	if (!Key.IsValid() || Key == Old)
	{
		return;
	}
	for (int32 i = 0; i < static_cast<int32>(EPABKeyAction::Count); ++i)
	{
		const EPABKeyAction Other = static_cast<EPABKeyAction>(i);
		if (Other != Action && GetKey(Other) == Key)
		{
			StoreKey(Other, Old);
		}
	}
	StoreKey(Action, Key);
	SaveSettings();
	OnKeyBindingsChanged.Broadcast();
}

void UPABGameUserSettings::ApplyNonResolutionSettings()
{
	Super::ApplyNonResolutionSettings();
	AntiAliasingMethod = SanitizeAntiAliasing(AntiAliasingMethod);
	SetCVarInt(TEXT("r.AntiAliasingMethod"), AntiAliasingMethod.GetValue());
	SetCVarInt(TEXT("r.TemporalAA.Upsampling"), bTemporalUpsampling ? 1 : 0);
}

void UPABGameUserSettings::ApplyAudio(const UObject* WorldContext) const
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}
	if (FAudioDeviceHandle Device = World->GetAudioDevice())
	{
		Device->SetTransientPrimaryVolume(FMath::Clamp(MasterVolume, 0.f, 1.f));
	}
}
