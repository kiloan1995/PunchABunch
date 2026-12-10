// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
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

	UPROPERTY(Config) float MasterVolume = 1.f;
	UPROPERTY(Config) float MusicVolume = 0.6f;
	UPROPERTY(Config) float SfxVolume = 0.9f;

	/** Pushes master volume to the audio device and music volume to the running music track. */
	void ApplyAudio(const UObject* WorldContext) const;
};
