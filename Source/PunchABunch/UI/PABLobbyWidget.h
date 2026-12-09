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
	APABLobbyPlayerController* GetPC() const;

	UPROPERTY(Transient) TObjectPtr<UTextBlock> Subtitle;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> PlayersHeading;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> RulesHint;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ColorName;
	UPROPERTY(Transient) TObjectPtr<UBorder> ColorSwatch;
	UPROPERTY(Transient) TObjectPtr<UPABButton> ReadyButton;
	UPROPERTY(Transient) TObjectPtr<UPABButton> StartButton;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> Tip;

	FRow Rows[MaxRows];
	TSharedPtr<FPABSelector> RoundsSel;
	TSharedPtr<FPABSelector> LivesSel;
	TSharedPtr<FPABSelector> ArenaSel;
	TSharedPtr<FPABSelector> RotationSel;
	bool bLastReady = false;
	int32 TipIndex = 0;
	float TipTimer = 0.f;
};
