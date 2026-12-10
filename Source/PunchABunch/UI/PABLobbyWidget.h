// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "UI/PABMenuWidget.h"
#include "UI/PABUIStyle.h"
#include "PABLobbyWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UImage;
class UTextBlock;
class UVerticalBox;
class APABLobbyPlayerController;
class APABPlayerState;
class UTexture2D;

/**
 * Lobby screen in two layouts: the host's (Artboard/styles_lobby_host: rules on the left, arena card
 * bottom-left, wizards top-right, big Start button) and a guest's (Artboard/styles_lobby_client: logo and
 * buttons on the left, arena card and wizards on the right). The one for the local player's role is shown.
 */
UCLASS()
class PUNCHABUNCH_API UPABLobbyWidget : public UPABMenuWidget
{
	GENERATED_BODY()

public:
	void UpdateLobby();

protected:
	virtual void BuildMenu() override;

private:
	static constexpr int32 MaxRows = 8;

	/** One wizard in the player list (host and client rows use different parts). */
	struct FPlayerRow
	{
		UWidget* Root = nullptr;
		/** Portrait: house-colored disc + tinted hat in a gold ring; Empty replaces it for an open seat. */
		UWidget* Portrait = nullptr;
		UBorder* Disc = nullptr;
		UImage* Hat = nullptr;
		UImage* Empty = nullptr;
		UTextBlock* Name = nullptr;
		/** Host layout: ready dot and the "Host" tag. */
		UBorder* Dot = nullptr;
		UWidget* HostTag = nullptr;
		/** Client layout: crown left of the host, ready badge / hourglass on the right. */
		UImage* Crown = nullptr;
		UImage* Badge = nullptr;
		UImage* Waiting = nullptr;
	};

	/** Widgets of one layout that UpdateLobby fills. */
	struct FView
	{
		UWidget* Layer = nullptr;
		UTextBlock* ArenaTitle = nullptr;
		UImage* Thumb = nullptr;
		UTextBlock* PlayersHeading = nullptr;
		UBorder* ColorSwatch = nullptr;
		UTextBlock* ColorName = nullptr;
		FPlayerRow Rows[MaxRows];
	};

	UWidget* BuildHost();
	UWidget* BuildClient();
	/** Gold ring portrait for a player row. */
	UWidget* MakePortrait(FPlayerRow& Row, float Size);
	/** "◀ swatch ▶" house color picker in a compact settings row. */
	UWidget* MakeColorRow(FView& View, float Width);
	/** Compact row: icon, label, then a control on the right. */
	UWidget* MakeCompactRow(const TCHAR* IconTex, const FString& Label, UWidget* Control, float Height);
	void UpdateView(FView& View, const TArray<const APABPlayerState*>& Players, const APABPlayerState* Me, bool bHostLayout);
	void SetThumbnail(UImage* Image, UTexture2D* Texture, const FVector2D& Size, bool bPortraitCrop);
	/** Fades between the lobby and the settings screen. */
	void ShowOptions(bool bShow);
	void ApplyOptions(bool bShow);
	APABLobbyPlayerController* GetPC() const;

	UPROPERTY(Transient) TObjectPtr<UWidget> MainLayer;
	UPROPERTY(Transient) TObjectPtr<class UPABOptionsWidget> Options;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> StatusText;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> TipText;
	UPROPERTY(Transient) TObjectPtr<class UCanvasPanelSlot> StatusSlot;

	// Host layout
	UPROPERTY(Transient) TObjectPtr<UTextBlock> HostArenaValue;
	UPROPERTY(Transient) TObjectPtr<UPABButton> HostArenaPrev;
	UPROPERTY(Transient) TObjectPtr<UPABButton> HostArenaNext;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> HostRoundsText;
	UPROPERTY(Transient) TObjectPtr<UPABButton> StartButton;

	// Client layout
	UPROPERTY(Transient) TObjectPtr<UPABButton> ReadyButton;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ClientRoundsValue;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ClientLivesValue;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ClientSpeedValue;

	FView HostView;
	FView ClientView;
	TSharedPtr<FPABSelector> LivesSel;
	TSharedPtr<FPABSelector> SpeedSel;
	UTexture2D* ShownThumb = nullptr;
	bool bLastReady = false;
	bool bLastHost = false;
	int32 TipIndex = 0;
	float TipTimer = 0.f;
};
