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
