// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/PABUIStyle.h"
#include "PABLobbyWidget.generated.h"

class UBorder;
class UTextBlock;
class APABLobbyPlayerController;

/** Lobby screen: wizard list with ready states, host rules, color pick, ready / start / leave. */
UCLASS()
class PUNCHABUNCH_API UPABLobbyWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual bool Initialize() override;
	void UpdateLobby();

private:
	static constexpr int32 MaxRows = 8;

	struct FRow
	{
		UBorder* Root = nullptr;
		UBorder* Swatch = nullptr;
		UTextBlock* Name = nullptr;
		UTextBlock* Tag = nullptr;
	};

	void Build();
	void ShowOptions(bool bShow);
	APABLobbyPlayerController* GetPC() const;

	UPROPERTY(Transient) TObjectPtr<UWidget> MainLayer;
	UPROPERTY(Transient) TObjectPtr<class UPABOptionsWidget> Options;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ArenaTitle;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> PlayersInfo;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> AddressText;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> HostLine;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> PlayersHeading;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> RulesHint;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ColorName;
	UPROPERTY(Transient) TObjectPtr<UBorder> ColorSwatch;
	UPROPERTY(Transient) TObjectPtr<UPABButton> ReadyButton;
	UPROPERTY(Transient) TObjectPtr<UPABButton> StartButton;
	/** Sparkle wrappers around Ready / Start: toggled instead of the buttons so the twinkles hide too. */
	UPROPERTY(Transient) TObjectPtr<UWidget> ReadyWrap;
	UPROPERTY(Transient) TObjectPtr<UWidget> StartWrap;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> Tip;

	FRow Rows[MaxRows];
	TSharedPtr<FPABSelector> LivesSel;
	TSharedPtr<FPABSelector> SpeedSel;
	TSharedPtr<FPABSelector> ArenaSel;
	bool bLastReady = false;
	int32 TipIndex = 0;
	float TipTimer = 0.f;
};
