// Copyright Punch A Bunch.
#include "UI/PABUIStyle.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/ProgressBar.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "FX/PABAudio.h"
#include "Styling/CoreStyle.h"

namespace PABUI
{
	const FLinearColor Parchment(0.045f, 0.03f, 0.16f, 0.93f);
	const FLinearColor ParchmentDark(0.95f, 0.68f, 0.22f, 1.f);
	// Text colours are authored in sRGB (picked from the artboards) and converted to linear.
	const FLinearColor Ink = FLinearColor::FromSRGBColor(FColor(255, 243, 222));
	const FLinearColor InkSoft = FLinearColor::FromSRGBColor(FColor(204, 188, 240));
	const FLinearColor Gold = FLinearColor::FromSRGBColor(FColor(255, 196, 64));
	const FLinearColor TitleOutline = FLinearColor::FromSRGBColor(FColor(52, 14, 48));
	const FLinearColor WaxRed(0.8f, 0.12f, 0.2f, 1.f);
	const FLinearColor Night(0.03f, 0.02f, 0.1f, 0.85f);

	namespace
	{
		// Texture layout (see generate_ui_art.py): logical draw size and 9-slice margins (UV fractions).
		const FVector2D ButtonSize(256.f, 72.f);
		const FMargin ButtonMargin(0.13f, 0.3f);
		const FVector2D PanelSize(160.f, 160.f);
		const FMargin PanelMargin(0.2f);
		const FVector2D PlaqueSize(384.f, 88.f);
		const FMargin PlaqueMargin(0.14f, 0.36f);
		const FVector2D RibbonSize(384.f, 80.f);
		const FMargin RibbonMargin(0.22f, 0.f);
		const FVector2D FieldSize(128.f, 36.f);
		const FMargin FieldMargin(0.1f, 0.3f);

		const FLinearColor TextShadow(0.02f, 0.f, 0.04f, 0.8f);
		const FLinearColor RibbonInk = FLinearColor::FromSRGBColor(FColor(84, 36, 8));
		const FLinearColor PlaqueGold = FLinearColor::FromSRGBColor(FColor(255, 214, 110));
	}

	FSlateFontInfo Font(int32 Size, FName Typeface)
	{
		// Alegreya (SIL OFL) composite font, imported by Scripts/Content/UI/import_ui_art.py.
		static TWeakObjectPtr<const UObject> Cached;
		if (!Cached.IsValid())
		{
			Cached = LoadObject<UFont>(nullptr, TEXT("/Game/PAB/UI/F_PAB.F_PAB"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		}
		if (const UObject* Custom = Cached.Get())
		{
			return FSlateFontInfo(Custom, Size, Typeface);
		}
		const bool bBold = Typeface != FName(TEXT("Regular"));
		return FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size);
	}

	FSlateFontInfo Font(int32 Size, bool bBold)
	{
		return Font(Size, bBold ? FName(TEXT("Bold")) : FName(TEXT("Regular")));
	}

	FSlateBrush RoundedBrush(const FLinearColor& Fill, float Radius, const FLinearColor& Outline, float OutlineWidth)
	{
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
		Brush.TintColor = FSlateColor(Fill);
		Brush.OutlineSettings = FSlateBrushOutlineSettings(FVector4(Radius, Radius, Radius, Radius), FSlateColor(Outline), OutlineWidth);
		Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		return Brush;
	}

	UTexture2D* Tex(const TCHAR* Name)
	{
		const FString Path = FString::Printf(TEXT("/Game/PAB/UI/Textures/%s.%s"), Name, Name);
		return LoadObject<UTexture2D>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}

	FSlateBrush TexBrush(const TCHAR* Name, const FVector2D& Size, const FMargin& Margin, const FLinearColor& Tint)
	{
		FSlateBrush Brush;
		if (UTexture2D* T = Tex(Name))
		{
			Brush.SetResourceObject(T);
			Brush.ImageSize = Size;
			Brush.Margin = Margin;
			Brush.DrawAs = (Margin.Left > 0.f || Margin.Top > 0.f) ? ESlateBrushDrawType::Box : ESlateBrushDrawType::Image;
			Brush.TintColor = FSlateColor(Tint);
			return Brush;
		}
		// Fallback before the art is imported: flat night box with gold trim.
		return RoundedBrush(FLinearColor(Parchment.R * Tint.R, Parchment.G * Tint.G, Parchment.B * Tint.B, Parchment.A * Tint.A), 12.f, ParchmentDark, 2.f);
	}

	FButtonStyle ButtonStyle(EPABButton Kind)
	{
		const TCHAR* Base = Kind == EPABButton::Primary ? TEXT("T_UI_BtnPrimary_") : TEXT("T_UI_BtnSecondary_");
		auto B = [Base](const TCHAR* State) { return TexBrush(*(FString(Base) + State), ButtonSize, ButtonMargin); };
		FButtonStyle Style;
		Style.SetNormal(B(TEXT("Normal")));
		Style.SetHovered(B(TEXT("Hover")));
		Style.SetPressed(B(TEXT("Pressed")));
		Style.SetDisabled(B(TEXT("Disabled")));
		// The textures carry transparent room for the glow; keep captions inside the painted face.
		Style.SetNormalPadding(FMargin(34.f, 10.f, 34.f, 12.f));
		Style.SetPressedPadding(FMargin(34.f, 12.f, 34.f, 10.f));
		return Style;
	}

	FButtonStyle ArrowStyle(int32 Dir)
	{
		const TCHAR* Name = Dir < 0 ? TEXT("T_UI_ArrowLeft") : TEXT("T_UI_ArrowRight");
		const FVector2D Size(44.f, 44.f);
		FButtonStyle Style;
		Style.SetNormal(TexBrush(Name, Size, FMargin(0.f), FLinearColor(0.88f, 0.88f, 0.88f, 1.f)));
		Style.SetHovered(TexBrush(Name, Size, FMargin(0.f), FLinearColor::White));
		Style.SetPressed(TexBrush(Name, Size, FMargin(0.f), FLinearColor(0.65f, 0.6f, 0.6f, 1.f)));
		Style.SetDisabled(TexBrush(Name, Size, FMargin(0.f), FLinearColor(0.35f, 0.32f, 0.42f, 0.5f)));
		Style.SetNormalPadding(FMargin(0.f));
		Style.SetPressedPadding(FMargin(0.f, 2.f, 0.f, 0.f));
		return Style;
	}

	FButtonStyle SquareStyle()
	{
		const FVector2D Size(64.f, 64.f);
		const FMargin M(0.3f);
		FButtonStyle Style;
		Style.SetNormal(TexBrush(TEXT("T_UI_BtnSquare_Normal"), Size, M));
		Style.SetHovered(TexBrush(TEXT("T_UI_BtnSquare_Hover"), Size, M));
		Style.SetPressed(TexBrush(TEXT("T_UI_BtnSquare_Pressed"), Size, M));
		Style.SetDisabled(TexBrush(TEXT("T_UI_BtnSquare_Normal"), Size, M, FLinearColor(0.5f, 0.5f, 0.5f, 0.6f)));
		Style.SetNormalPadding(FMargin(14.f, 13.f, 14.f, 15.f));
		Style.SetPressedPadding(FMargin(14.f, 15.f, 14.f, 13.f));
		return Style;
	}

	FButtonStyle TabStyle(bool bSelected)
	{
		const FVector2D Size(96.f, 32.f);
		const FMargin M(0.15f, 0.35f);
		FButtonStyle Style;
		const TCHAR* Normal = bSelected ? TEXT("T_UI_Tab_Selected") : TEXT("T_UI_Tab_Normal");
		Style.SetNormal(TexBrush(Normal, Size, M));
		Style.SetHovered(TexBrush(bSelected ? Normal : TEXT("T_UI_Tab_Hover"), Size, M));
		Style.SetPressed(TexBrush(Normal, Size, M, FLinearColor(0.8f, 0.8f, 0.8f, 1.f)));
		Style.SetDisabled(TexBrush(Normal, Size, M, FLinearColor(0.5f, 0.5f, 0.5f, 0.6f)));
		Style.SetNormalPadding(FMargin(18.f, 8.f, 18.f, 9.f));
		Style.SetPressedPadding(FMargin(18.f, 9.f, 18.f, 8.f));
		return Style;
	}

	FSlateBrush RowBrush(bool bMe)
	{
		return TexBrush(bMe ? TEXT("T_UI_ScoreRow_Me") : TEXT("T_UI_ScoreRow"), FVector2D(128.f, 36.f), FMargin(0.1f, 0.3f));
	}

	FSlateBrush RankBrush(int32 Rank, float Size)
	{
		const TCHAR* Name = Rank == 1 ? TEXT("T_UI_Rank1") : Rank == 2 ? TEXT("T_UI_Rank2") : Rank == 3 ? TEXT("T_UI_Rank3") : TEXT("T_UI_RankN");
		return TexBrush(Name, FVector2D(Size, Size));
	}

	UTextBlock* Text(UWidgetTree* Tree, const FString& Content, int32 Size, const FLinearColor& Color, bool bShadow)
	{
		UTextBlock* T = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		T->SetText(FText::FromString(Content));
		T->SetFont(Font(Size));
		T->SetColorAndOpacity(FSlateColor(Color));
		if (bShadow)
		{
			T->SetShadowOffset(FVector2D(1.5f, 2.5f));
			T->SetShadowColorAndOpacity(TextShadow);
		}
		return T;
	}

	UTextBlock* Title(UWidgetTree* Tree, const FString& Content, int32 Size, const FLinearColor& Color)
	{
		UTextBlock* T = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		T->SetText(FText::FromString(Content));
		FSlateFontInfo F = Font(Size, FName(TEXT("Black")));
		F.OutlineSettings.OutlineSize = FMath::Max(2, Size / 14);
		F.OutlineSettings.OutlineColor = TitleOutline;
		T->SetFont(F);
		T->SetColorAndOpacity(FSlateColor(Color));
		T->SetShadowOffset(FVector2D(0.f, FMath::Max(3.f, Size / 12.f)));
		T->SetShadowColorAndOpacity(FLinearColor(0.03f, 0.f, 0.06f, 0.7f));
		return T;
	}

	UTextBlock* Heading(UWidgetTree* Tree, const FString& Content, int32 Size)
	{
		UTextBlock* T = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		T->SetText(FText::FromString(Content));
		FSlateFontInfo F = Font(Size, FName(TEXT("ExtraBold")));
		F.OutlineSettings.OutlineSize = 1;
		F.OutlineSettings.OutlineColor = TitleOutline;
		T->SetFont(F);
		T->SetColorAndOpacity(FSlateColor(Gold));
		T->SetShadowOffset(FVector2D(0.f, 2.f));
		T->SetShadowColorAndOpacity(TextShadow);
		return T;
	}

	UImage* Icon(UWidgetTree* Tree, const TCHAR* TexName, float Size)
	{
		UImage* I = Tree->ConstructWidget<UImage>(UImage::StaticClass());
		if (Tex(TexName))
		{
			I->SetBrush(TexBrush(TexName, FVector2D(Size, Size)));
			I->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			I->SetVisibility(ESlateVisibility::Collapsed);
		}
		return I;
	}

	UBorder* Panel(UWidgetTree* Tree, float Padding)
	{
		UBorder* B = Tree->ConstructWidget<UBorder>(UBorder::StaticClass());
		B->SetBrush(TexBrush(TEXT("T_UI_Panel"), PanelSize, PanelMargin));
		B->SetPadding(FMargin(Padding));
		return B;
	}

	UWidget* Plaque(UWidgetTree* Tree, const FString& Caption, int32 Size, UTextBlock** OutText)
	{
		UBorder* B = Tree->ConstructWidget<UBorder>(UBorder::StaticClass());
		B->SetBrush(TexBrush(TEXT("T_UI_Plaque"), PlaqueSize, PlaqueMargin));
		B->SetPadding(FMargin(76.f, 20.f, 76.f, 22.f));
		B->SetHorizontalAlignment(HAlign_Center);
		B->SetVerticalAlignment(VAlign_Center);
		UTextBlock* T = Title(Tree, Caption, Size, PlaqueGold);
		T->SetJustification(ETextJustify::Center);
		B->SetContent(T);
		if (OutText) { *OutText = T; }

		// Star crest sitting on the top edge.
		UOverlay* O = Tree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
		O->AddChildToOverlay(B)->SetPadding(FMargin(0.f, 22.f, 0.f, 0.f));
		UOverlaySlot* CS = O->AddChildToOverlay(Icon(Tree, TEXT("T_UI_Crest"), 64.f));
		CS->SetHorizontalAlignment(HAlign_Center);
		CS->SetVerticalAlignment(VAlign_Top);
		O->SetVisibility(ESlateVisibility::HitTestInvisible);
		return O;
	}

	UWidget* Ribbon(UWidgetTree* Tree, const FString& Caption, int32 Size)
	{
		UBorder* B = Tree->ConstructWidget<UBorder>(UBorder::StaticClass());
		B->SetBrush(TexBrush(TEXT("T_UI_Ribbon"), RibbonSize, RibbonMargin));
		// The band sits in the upper part of the texture; the tails hang below it.
		B->SetPadding(FMargin(96.f, 8.f, 96.f, 26.f));
		B->SetHorizontalAlignment(HAlign_Center);
		B->SetVerticalAlignment(VAlign_Center);
		UTextBlock* T = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		T->SetText(FText::FromString(Caption));
		T->SetFont(Font(Size, FName(TEXT("Bold"))));
		T->SetColorAndOpacity(FSlateColor(RibbonInk));
		T->SetShadowOffset(FVector2D(0.f, 1.f));
		T->SetShadowColorAndOpacity(FLinearColor(1.f, 0.9f, 0.6f, 0.6f));
		B->SetContent(T);
		return Sized(Tree, B, 0.f, 80.f);
	}

	UWidget* Chip(UWidgetTree* Tree, const TCHAR* IconTex, const FString& Caption, int32 Size, UTextBlock** OutText)
	{
		UBorder* B = Tree->ConstructWidget<UBorder>(UBorder::StaticClass());
		B->SetBrush(TexBrush(TEXT("T_UI_BtnSecondary_Normal"), ButtonSize, ButtonMargin));
		B->SetPadding(FMargin(28.f, 10.f, 32.f, 12.f));
		UHorizontalBox* H = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		if (IconTex)
		{
			H->AddChildToHorizontalBox(Icon(Tree, IconTex, Size * 2.f))->SetVerticalAlignment(VAlign_Center);
		}
		UTextBlock* T = Text(Tree, Caption, Size, Ink, true);
		UHorizontalBoxSlot* TS = H->AddChildToHorizontalBox(T);
		TS->SetVerticalAlignment(VAlign_Center);
		TS->SetPadding(FMargin(IconTex ? 10.f : 0.f, 0.f, 0.f, 0.f));
		B->SetContent(H);
		B->SetVisibility(ESlateVisibility::HitTestInvisible);
		if (OutText) { *OutText = T; }
		return B;
	}

	UWidget* Sparkled(UWidgetTree* Tree, UWidget* Content, float SparkleSize)
	{
		UOverlay* O = Tree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
		UOverlaySlot* CS = O->AddChildToOverlay(Content);
		CS->SetHorizontalAlignment(HAlign_Fill);
		CS->SetVerticalAlignment(VAlign_Fill);
		CS->SetPadding(FMargin(SparkleSize * 0.45f, 0.f));
		for (int32 Side = 0; Side < 2; ++Side)
		{
			UImage* S = Icon(Tree, TEXT("T_UI_Sparkle"), SparkleSize * 1.6f);
			UOverlaySlot* SS = O->AddChildToOverlay(S);
			SS->SetHorizontalAlignment(Side == 0 ? HAlign_Left : HAlign_Right);
			SS->SetVerticalAlignment(VAlign_Center);
		}
		return O;
	}

	UWidget* Sized(UWidgetTree* Tree, UWidget* Content, float Width, float Height)
	{
		USizeBox* Box = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		if (Width > 0.f) { Box->SetWidthOverride(Width); }
		if (Height > 0.f) { Box->SetHeightOverride(Height); }
		Box->SetContent(Content);
		return Box;
	}

	UEditableTextBox* TextField(UWidgetTree* Tree, const FString& InitialText, const FString& Hint)
	{
		UEditableTextBox* Box = Tree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass());
		FEditableTextBoxStyle Style = Box->GetWidgetStyle();
		Style.SetBackgroundImageNormal(TexBrush(TEXT("T_UI_TextField"), FieldSize, FieldMargin, FLinearColor(0.85f, 0.85f, 0.85f, 1.f)));
		Style.SetBackgroundImageHovered(TexBrush(TEXT("T_UI_TextField"), FieldSize, FieldMargin));
		Style.SetBackgroundImageFocused(TexBrush(TEXT("T_UI_TextField"), FieldSize, FieldMargin));
		Style.SetBackgroundImageReadOnly(TexBrush(TEXT("T_UI_TextField"), FieldSize, FieldMargin, FLinearColor(0.5f, 0.5f, 0.5f, 1.f)));
		Style.SetFont(Font(20, false));
		Style.SetForegroundColor(FSlateColor(Ink));
		Style.SetFocusedForegroundColor(FSlateColor(FLinearColor::White));
		Style.SetPadding(FMargin(14.f, 9.f));
		Box->SetWidgetStyle(Style);
		Box->SetText(FText::FromString(InitialText));
		Box->SetHintText(FText::FromString(Hint));
		return Box;
	}

	UBorder* Inset(UWidgetTree* Tree, UWidget* Content)
	{
		UBorder* B = Tree->ConstructWidget<UBorder>(UBorder::StaticClass());
		B->SetBrush(TexBrush(TEXT("T_UI_TextField"), FieldSize, FieldMargin));
		B->SetPadding(FMargin(10.f, 6.f));
		B->SetHorizontalAlignment(HAlign_Center);
		B->SetVerticalAlignment(VAlign_Center);
		B->SetContent(Content);
		return B;
	}

	UBorder* InsetPanel(UWidgetTree* Tree, float Padding)
	{
		UBorder* B = Tree->ConstructWidget<UBorder>(UBorder::StaticClass());
		B->SetBrush(TexBrush(TEXT("T_UI_Inset"), FVector2D(64.f, 64.f), FMargin(0.25f)));
		B->SetPadding(FMargin(Padding));
		return B;
	}

	UWidget* Spacer(UWidgetTree* Tree, float Height)
	{
		USpacer* S = Tree->ConstructWidget<USpacer>(USpacer::StaticClass());
		S->SetSize(FVector2D(1.f, Height));
		return S;
	}
}

// ------------------------------------------------------------------------------- Button

UPABButton* UPABButton::Make(UWidgetTree* Tree, const FString& Caption, int32 FontSize, EPABButton Kind, TFunction<void()> OnClick, const TCHAR* IconTex)
{
	UPABButton* Button = Tree->ConstructWidget<UPABButton>(UPABButton::StaticClass());
	Button->SetStyle(PABUI::ButtonStyle(Kind));
	Button->OnClickedNative = MoveTemp(OnClick);
	Button->OnClicked.AddUniqueDynamic(Button, &UPABButton::HandleClicked);
	Button->OnHovered.AddUniqueDynamic(Button, &UPABButton::HandleHovered);
	Button->Label = PABUI::Text(Tree, Caption, FontSize, PABUI::Ink, true);
	Button->Label->SetFont(PABUI::Font(FontSize, FName(TEXT("Bold"))));
	Button->Label->SetJustification(ETextJustify::Center);
	if (IconTex && PABUI::Tex(IconTex))
	{
		// Icon on the left, caption centred in the remaining space (balanced by a spacer on the right).
		const float IconSize = FMath::RoundToFloat(FontSize * 1.8f);
		UHorizontalBox* H = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		H->AddChildToHorizontalBox(PABUI::Icon(Tree, IconTex, IconSize))->SetVerticalAlignment(VAlign_Center);
		UHorizontalBoxSlot* LS = H->AddChildToHorizontalBox(Button->Label);
		LS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		LS->SetVerticalAlignment(VAlign_Center);
		LS->SetPadding(FMargin(8.f, 0.f));
		H->AddChildToHorizontalBox(PABUI::Sized(Tree, PABUI::Spacer(Tree, 1.f), IconSize));
		Button->SetContent(H);
	}
	else
	{
		Button->SetContent(Button->Label);
	}
	return Button;
}

UPABButton* UPABButton::MakeArrow(UWidgetTree* Tree, int32 Dir, TFunction<void()> OnClick)
{
	UPABButton* Button = Tree->ConstructWidget<UPABButton>(UPABButton::StaticClass());
	Button->SetStyle(PABUI::ArrowStyle(Dir));
	Button->OnClickedNative = MoveTemp(OnClick);
	Button->OnClicked.AddUniqueDynamic(Button, &UPABButton::HandleClicked);
	Button->OnHovered.AddUniqueDynamic(Button, &UPABButton::HandleHovered);
	if (!PABUI::Tex(TEXT("T_UI_ArrowLeft")))
	{
		// No art yet: fall back to a caption.
		Button->SetStyle(PABUI::ButtonStyle(EPABButton::Secondary));
		Button->Label = PABUI::Text(Tree, Dir < 0 ? TEXT("<") : TEXT(">"), 18, PABUI::Ink, true);
		Button->SetContent(Button->Label);
	}
	return Button;
}

UPABButton* UPABButton::MakeIcon(UWidgetTree* Tree, const TCHAR* IconTex, TFunction<void()> OnClick)
{
	UPABButton* Button = Tree->ConstructWidget<UPABButton>(UPABButton::StaticClass());
	Button->SetStyle(PABUI::SquareStyle());
	Button->OnClickedNative = MoveTemp(OnClick);
	Button->OnClicked.AddUniqueDynamic(Button, &UPABButton::HandleClicked);
	Button->OnHovered.AddUniqueDynamic(Button, &UPABButton::HandleHovered);
	Button->SetContent(PABUI::Icon(Tree, IconTex, 48.f));
	return Button;
}

UPABButton* UPABButton::MakeTab(UWidgetTree* Tree, const FString& Caption, int32 FontSize, TFunction<void()> OnClick)
{
	UPABButton* Button = Make(Tree, Caption, FontSize, EPABButton::Secondary, MoveTemp(OnClick));
	Button->SetStyle(PABUI::TabStyle(false));
	return Button;
}

void UPABButton::SetCaption(const FString& Caption)
{
	if (Label)
	{
		Label->SetText(FText::FromString(Caption));
	}
}

void UPABButton::SetKind(EPABButton Kind)
{
	SetStyle(PABUI::ButtonStyle(Kind));
}

void UPABButton::HandleClicked()
{
	PABAudio::Play(this, EPABSfx::Click, 0.8f, 0.03f);
	if (OnClickedNative)
	{
		OnClickedNative();
	}
}

void UPABButton::HandleHovered()
{
	if (GetIsEnabled())
	{
		PABAudio::Play(this, EPABSfx::Hover, 0.35f, 0.05f);
	}
}

// ------------------------------------------------------------------------------- Slider

UPABSlider* UPABSlider::Make(UWidgetTree* Tree, float Value, TFunction<void(float)> OnChanged)
{
	UPABSlider* Slider = Tree->ConstructWidget<UPABSlider>(UPABSlider::StaticClass());
	FSliderStyle Style;
	// The groove and the violet fill are a progress bar behind the slider; the slider bar itself is invisible.
	FSlateBrush NoBar;
	NoBar.DrawAs = ESlateBrushDrawType::NoDrawType;
	Style.SetNormalBarImage(NoBar);
	Style.SetHoveredBarImage(NoBar);
	Style.SetDisabledBarImage(NoBar);
	const FSlateBrush Thumb = PABUI::TexBrush(TEXT("T_UI_SliderThumb"), FVector2D(32.f, 32.f), FMargin(0.f), FLinearColor(0.94f, 0.94f, 0.94f, 1.f));
	Style.SetNormalThumbImage(Thumb);
	Style.SetHoveredThumbImage(PABUI::TexBrush(TEXT("T_UI_SliderThumb"), FVector2D(36.f, 36.f)));
	Style.SetDisabledThumbImage(Thumb);
	Style.SetBarThickness(12.f);
	Slider->SetWidgetStyle(Style);

	Slider->Fill = Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
	FProgressBarStyle BarStyle;
	BarStyle.SetBackgroundImage(PABUI::TexBrush(TEXT("T_UI_SliderBar"), FVector2D(64.f, 12.f), FMargin(0.15f, 0.4f)));
	BarStyle.SetFillImage(PABUI::TexBrush(TEXT("T_UI_SliderFill"), FVector2D(64.f, 12.f), FMargin(0.15f, 0.4f)));
	Slider->Fill->SetWidgetStyle(BarStyle);
	Slider->Fill->SetFillColorAndOpacity(FLinearColor::White);
	Slider->Fill->SetVisibility(ESlateVisibility::HitTestInvisible);
	UOverlay* O = Tree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	UOverlaySlot* FS = O->AddChildToOverlay(PABUI::Sized(Tree, Slider->Fill, 0.f, 14.f));
	FS->SetHorizontalAlignment(HAlign_Fill);
	FS->SetVerticalAlignment(VAlign_Center);
	FS->SetPadding(FMargin(4.f, 0.f)); // the thumb centre never reaches the very ends
	UOverlaySlot* SS = O->AddChildToOverlay(Slider);
	SS->SetHorizontalAlignment(HAlign_Fill);
	SS->SetVerticalAlignment(VAlign_Fill);
	Slider->Root = O;
	Slider->SetValueAndFill(Value);
	Slider->SetStepSize(0.05f);
	Slider->OnChangedNative = MoveTemp(OnChanged);
	Slider->OnValueChanged.AddUniqueDynamic(Slider, &UPABSlider::HandleChanged);
	return Slider;
}

void UPABSlider::SetValueAndFill(float NewValue)
{
	SetValue(NewValue);
	if (Fill) { Fill->SetPercent(NewValue); }
}

void UPABSlider::HandleChanged(float NewValue)
{
	if (Fill) { Fill->SetPercent(NewValue); }
	if (OnChangedNative)
	{
		OnChangedNative(NewValue);
	}
}

// ------------------------------------------------------------------------------- Selector

TSharedRef<FPABSelector> FPABSelector::Make(UWidgetTree* Tree, const TArray<FString>& InOptions, int32 InIndex, float ValueWidth, TFunction<void(int32)> InOnChanged)
{
	TSharedRef<FPABSelector> Sel = MakeShared<FPABSelector>();
	Sel->Options = InOptions;
	Sel->Index = FMath::Clamp(InIndex, 0, FMath::Max(0, InOptions.Num() - 1));
	Sel->OnChanged = MoveTemp(InOnChanged);

	TWeakPtr<FPABSelector> Weak = Sel;
	Sel->Root = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Sel->Left = UPABButton::MakeArrow(Tree, -1, [Weak]() { if (auto S = Weak.Pin()) { S->Step(-1); } });
	Sel->Right = UPABButton::MakeArrow(Tree, 1, [Weak]() { if (auto S = Weak.Pin()) { S->Step(1); } });
	Sel->Value = PABUI::Text(Tree, Sel->Options.IsValidIndex(Sel->Index) ? Sel->Options[Sel->Index] : FString(), 19, PABUI::Ink);
	Sel->Value->SetJustification(ETextJustify::Center);

	Sel->Root->AddChildToHorizontalBox(PABUI::Sized(Tree, Sel->Left, 44.f, 44.f))->SetVerticalAlignment(VAlign_Center);
	UHorizontalBoxSlot* ValueSlot = Sel->Root->AddChildToHorizontalBox(PABUI::Sized(Tree, PABUI::Inset(Tree, Sel->Value), ValueWidth, 42.f));
	ValueSlot->SetVerticalAlignment(VAlign_Center);
	ValueSlot->SetPadding(FMargin(6.f, 0.f));
	Sel->Root->AddChildToHorizontalBox(PABUI::Sized(Tree, Sel->Right, 44.f, 44.f))->SetVerticalAlignment(VAlign_Center);
	return Sel;
}

void FPABSelector::Step(int32 Dir)
{
	if (OnStep)
	{
		OnStep(Dir);
		return;
	}
	if (Options.Num() == 0)
	{
		return;
	}
	SetIndex((Index + Dir + Options.Num()) % Options.Num(), true);
}

void FPABSelector::SetIndex(int32 NewIndex, bool bNotify)
{
	if (!Options.IsValidIndex(NewIndex))
	{
		return;
	}
	Index = NewIndex;
	if (Value)
	{
		Value->SetText(FText::FromString(Options[Index]));
	}
	if (bNotify && OnChanged)
	{
		OnChanged(Index);
	}
}

void FPABSelector::SetEnabled(bool bEnabled)
{
	if (Left) { Left->SetIsEnabled(bEnabled); }
	if (Right) { Right->SetIsEnabled(bEnabled); }
}
