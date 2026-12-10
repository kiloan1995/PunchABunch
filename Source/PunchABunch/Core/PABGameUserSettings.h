// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "SceneUtils.h"
#include "PABGameUserSettings.generated.h"

/** Graphics settings come from UGameUserSettings; this adds the audio volumes. Saved in GameUserSettings.ini. */
UCLASS(Config = GameUserSettings, ConfigDoNotCheckDefaults)
class PUNCHABUNCH_API UPABGameUserSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	UPABGameUserSettings(const FObjectInitializer& ObjectInitializer);

	static UPABGameUserSettings* Get();

	/** Frame limit for new installs and "Reset to Defaults". */
	static constexpr float DefaultFrameRateLimit = 60.f;

	virtual void SetToDefaults() override;
	virtual void ApplyNonResolutionSettings() override;

	/**
	 * Drives r.AntiAliasingMethod. MSAA only works with forward shading and this project renders deferred,
	 * so it is never offered (a saved AAM_MSAA falls back to TAA). Defaults to the project setting.
	 */
	UPROPERTY(Config) TEnumAsByte<EAntiAliasingMethod> AntiAliasingMethod = AAM_None;

	/** Returns the method, or TAA when it is unknown or not supported by the deferred renderer (MSAA). */
	static EAntiAliasingMethod SanitizeAntiAliasing(int32 Method);
	/** r.TemporalAA.Upsampling: only used with TAA (TSR always upsamples, the others never do). */
	UPROPERTY(Config) bool bTemporalUpsampling = true;

	UPROPERTY(Config) float MasterVolume = 1.f;
	UPROPERTY(Config) float MusicVolume = 0.6f;
	UPROPERTY(Config) float SfxVolume = 0.9f;

	/** Pushes master volume to the audio device and music volume to the running music track. */
	void ApplyAudio(const UObject* WorldContext) const;
};
