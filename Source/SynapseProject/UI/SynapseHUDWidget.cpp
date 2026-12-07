// 파일 역할: 체력 비율을 받아 원호 형태의 HUD를 직접 그린다. 체력의 증감이나 사망 판정은 체력 컴포넌트의 역할이다.
#include "SynapseHUDWidget.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElementTypes.h"
#include "styling/WidgetStyle.h"
#include "Player/SynapseProjectCharacter.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "Styling/CoreStyle.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"

// ==================================================
// 권총 아이콘 그리기 자원
// 재질 참조와 브러시 설정을 생성자에서 준비한다.
// ==================================================
// 기능: 부모 초기화 후 권총 아이콘의 재질/브러시를 준비한다. 실제 탄약은 NativeTick이 플레이어에서 읽는다.
USynapseHUDWidget::USynapseHUDWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Icon(
	    TEXT("/Game/_Assets/UI/HUD/M_HanSora_PistolIcon.M_HanSora_PistolIcon"));
	PistolIconMaterial = Icon.Object;
	PistolIconBrush.SetResourceObject(PistolIconMaterial);
	PistolIconBrush.ImageSize = FVector2D(96.0, 96.0);
	PistolIconBrush.DrawAs = ESlateBrushDrawType::Image;
}

void USynapseHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	CreateDamageVignetteTexture();
}

void USynapseHUDWidget::CreateDamageVignetteTexture()
{
	if (DamageVignetteTexture)
		return;
	// 한 번 생성하는 작은 RGBA 마스크. 중앙은 완전히 투명하며 테두리만 부드럽게 붉어진다.
	constexpr int32 Size = 256;
	TArray<FColor> Pixels;
	Pixels.SetNumUninitialized(Size * Size);
	for (int32 Y = 0; Y < Size; ++Y)
	{
		for (int32 X = 0; X < Size; ++X)
		{
			const float U = 2.0f * X / (Size - 1) - 1.0f;
			const float V = 2.0f * Y / (Size - 1) - 1.0f;
			const float Radius = FMath::Sqrt(U * U + V * V);
			const float Edge = FMath::SmoothStep(0.58f, 1.15f, Radius);
			const float Mottle =
			    0.88f + 0.06f * FMath::Sin(U * 19.0f + V * 11.0f) + 0.06f * FMath::Sin(U * 31.0f - V * 23.0f);
			Pixels[Y * Size + X] = FColor(175, 5, 12, static_cast<uint8>(FMath::RoundToInt(255.0f * Edge * Mottle)));
		}
	}
	DamageVignetteTexture = UTexture2D::CreateTransient(
	    Size, Size, PF_B8G8R8A8, NAME_None,
	    TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(Pixels.GetData()), Pixels.Num() * sizeof(FColor)));
	if (!DamageVignetteTexture)
		return;
	DamageVignetteTexture->Filter = TF_Bilinear;
	DamageVignetteTexture->AddressX = TA_Clamp;
	DamageVignetteTexture->AddressY = TA_Clamp;
	DamageVignetteTexture->SRGB = true;
	DamageVignetteTexture->UpdateResource();
	DamageVignetteBrush.SetResourceObject(DamageVignetteTexture);
	DamageVignetteBrush.ImageSize = FVector2D(Size, Size);
	DamageVignetteBrush.DrawAs = ESlateBrushDrawType::Image;
}

void USynapseHUDWidget::NotifyHealthDamage(float DamageRatio)
{
	if (HealthRatio > 0.0f && FMath::IsFinite(DamageRatio) && DamageRatio > 0.0f)
	{
		DamageFlash = FMath::Max(DamageFlash, FMath::Clamp(0.35f + DamageRatio * 2.0f, 0.0f, 1.0f));
	}
}

// ==================================================
// 표시값 조회와 변경 알림
// Pawn 탄약과 전달받은 체력 비율이 바뀌면 다시 그리기를 요청한다.
// ==================================================
// 기능: 위젯 갱신 시 현재 Pawn의 장착·탄약·장탄수를 읽고 표시값이 달라졌을 때 다시 그리기를 요청한다.
void USynapseHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	// 실제 타입은 const ASynapseProjectCharacter*. 컨트롤러가 조종하는 기존 캐릭터를 읽고 저장/소유하지 않는다.
	const auto* Player = Cast<ASynapseProjectCharacter>(GetOwningPlayerPawn());
	const auto* Controller = GetOwningPlayer();
	const bool bDamageVisible =
	    Player && HealthRatio > 0.0f && !Player->IsHidden() && Controller && !Controller->IsMoveInputIgnored();
	const float TargetSeverity =
	    bDamageVisible ? FMath::Clamp(1.0f - HealthRatio / FMath::Max(LowHealthThreshold, 0.01f), 0.0f, 1.0f) : 0.0f;
	LowHealthSeverity = FMath::FInterpTo(LowHealthSeverity, TargetSeverity, InDeltaTime, 6.0f);
	const float BeatsPerMinute = FMath::Lerp(70.0f, 125.0f, LowHealthSeverity);
	HeartbeatPhase = FMath::Fmod(HeartbeatPhase + FMath::Max(InDeltaTime, 0.0f) * BeatsPerMinute / 60.0f, 1.0f);
	// 한 주기 안의 두 부드러운 봉우리로 '두근-두근'을 표현한다. 화면/카메라는 흔들지 않는다.
	const float FirstBeat = FMath::Exp(-FMath::Square((HeartbeatPhase - 0.18f) / 0.075f));
	const float SecondBeat = 0.65f * FMath::Exp(-FMath::Square((HeartbeatPhase - 0.42f) / 0.09f));
	DamageFlash = FMath::Max(0.0f, DamageFlash - FMath::Max(InDeltaTime, 0.0f) * 3.0f);
	const float PreviousOpacity = DamageVignetteOpacity;
	DamageVignetteOpacity =
	    bDamageVisible ? FMath::Clamp(LowHealthSeverity * 0.55f * (0.55f + 0.45f * FMath::Max(FirstBeat, SecondBeat)) +
	                                      DamageFlash * 0.3f,
	                                  0.0f, 0.75f)
	                   : 0.0f;
	if (!FMath::IsNearlyEqual(PreviousOpacity, DamageVignetteOpacity, 0.0001f))
	{
		InvalidateLayoutAndVolatility();
	}
	const bool bVisible = Player && Player->HasGunEquipped();
	const int32 Capacity = Player ? Player->GetPistolMagazineCapacity() : 0;
	const int32 Ammo = Player ? FMath::Clamp(Player->GetPistolAmmo(), 0, Capacity) : 0;
	if (bShowPistol != bVisible || DisplayedAmmo != Ammo || DisplayedMagazineCapacity != Capacity)
	{
		bShowPistol = bVisible;
		DisplayedAmmo = Ammo;
		DisplayedMagazineCapacity = Capacity;
		InvalidateLayoutAndVolatility();
	}
}

// 기능: 체력 비율: 유한한 값을 0~1로 제한하고 실제 변경이 있을 때만 다시 그리기를 요청한다.
void USynapseHUDWidget::SetHealthRatio(float InHealthRatio)
{
	if (!FMath::IsFinite(InHealthRatio))
	{
		return;
	}

	const float NewRatio = FMath::Clamp(InHealthRatio, 0.0f, 1.0f);

	if (HealthRatio == NewRatio)
	{
		return;
	}

	HealthRatio = NewRatio;
	if (HealthRatio <= 0.0f)
	{
		LowHealthSeverity = DamageFlash = DamageVignetteOpacity = HeartbeatPhase = 0.0f;
	}

	// 변경된 값으로 화면을 다시 그리도록 요청
	InvalidateLayoutAndVolatility();
}

// ==================================================
// HUD 그리기 명령
// 체력 원호·아이콘·장탄수 문장을 Slate 출력 목록에 추가한다.
// ==================================================
// 기능: 체력 표시: 화면 오른쪽 아래의 원호를 선분으로 나누어 배경과 남은 체력을 그린다. 체력이 25% 이하이면 붉은색으로
// 표시한다.
int32 USynapseHUDWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
                                     const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
                                     int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	int32 DrawLayer = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle,
	                                     bParentEnabled);

	const FVector2D WidgetSize = AllottedGeometry.GetLocalSize();
	if (WidgetSize.X <= 0.0 || WidgetSize.Y <= 0.0)
	{
		return DrawLayer;
	}
	// 기존 원호·탄약 HUD보다 먼저 그려 정보의 가독성을 유지한다.
	if (DamageVignetteTexture && DamageVignetteOpacity > 0.001f)
	{
		FSlateDrawElement::MakeBox(OutDrawElements, ++DrawLayer, AllottedGeometry.ToPaintGeometry(),
		                           &DamageVignetteBrush, ESlateDrawEffect::None,
		                           FLinearColor(1.0f, 1.0f, 1.0f, DamageVignetteOpacity) *
		                               InWidgetStyle.GetColorAndOpacityTint());
	}

	// 위젯의 오른쪽 아래에 배치
	const float Radius = 64.0f;
	const float Margin = 48.0f;

	const FVector2f Center(static_cast<float>(WidgetSize.X) - Margin - Radius,
	                       static_cast<float>(WidgetSize.Y) - Margin - Radius);

	// 오른쪽으로 볼록한 220도 곡선
	const float StartAngle = -110.0f;
	const float ArcAngle = 220.0f;
	const int32 SegmentCount = 64;

	TArray<FVector2f> BackgroundPoints;
	TArray<FVector2f> HealthPoints;

	BackgroundPoints.Reserve(SegmentCount + 1);
	HealthPoints.Reserve(SegmentCount + 1);

	for (int32 Index = 0; Index <= SegmentCount; ++Index)
	{
		const float Alpha = static_cast<float>(Index) / SegmentCount;

		const float BackgroundAngle = FMath::DegreesToRadians(StartAngle + ArcAngle * Alpha);

		const float HealthAngle = FMath::DegreesToRadians(StartAngle + ArcAngle * Alpha * HealthRatio);

		BackgroundPoints.Add(Center + FVector2f(FMath::Cos(BackgroundAngle), FMath::Sin(BackgroundAngle)) * Radius);

		HealthPoints.Add(Center + FVector2f(FMath::Cos(HealthAngle), FMath::Sin(HealthAngle)) * Radius);
	}

	const FLinearColor WidgetTint = InWidgetStyle.GetColorAndOpacityTint();

	// 최대 체력 범위를 나타내는 흐린 배경
	++DrawLayer;

	FSlateDrawElement::MakeLines(OutDrawElements, DrawLayer, AllottedGeometry.ToPaintGeometry(), BackgroundPoints,
	                             ESlateDrawEffect::None, FLinearColor(1.0f, 1.0f, 1.0f, 0.18f) * WidgetTint, true,
	                             4.5f);

	// 남아 있는 체력 표시
	if (HealthRatio > 0.0f)
	{
		const FLinearColor HealthColor =
		    HealthRatio <= 0.25f ? FLinearColor(0.85f, 0.15f, 0.10f, 1.0f) : FLinearColor::White;

		++DrawLayer;

		FSlateDrawElement::MakeLines(OutDrawElements, DrawLayer, AllottedGeometry.ToPaintGeometry(), HealthPoints,
		                             ESlateDrawEffect::None, HealthColor * WidgetTint, true, 3.0f);
	}
	if (bShowPistol)
	{
		const FVector2f IconSize(96.0f, 96.0f);
		// &PistolIconBrush는 값 멤버의 주소다. MakeBox가 읽을 설정 포인터이며 새 브러시 생성이 아니다.
		FSlateDrawElement::MakeBox(
		    OutDrawElements, ++DrawLayer,
		    AllottedGeometry.ToPaintGeometry(IconSize, FSlateLayoutTransform(Center - IconSize * 0.5f)),
		    &PistolIconBrush, ESlateDrawEffect::None, FLinearColor::White * WidgetTint);
		const FString AmmoText = FString::Printf(TEXT("%d / %d"), DisplayedAmmo, DisplayedMagazineCapacity);
		const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 16);
		const FVector2D TextSize =
		    FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(AmmoText, Font);
		const FVector2f TextPosition(Center.X - static_cast<float>(TextSize.X) * 0.5f, Center.Y + 34.0f);
		FSlateDrawElement::MakeText(
		    OutDrawElements, ++DrawLayer,
		    AllottedGeometry.ToPaintGeometry(FVector2f(TextSize), FSlateLayoutTransform(TextPosition)), AmmoText, Font,
		    ESlateDrawEffect::None, FLinearColor::White * WidgetTint);
	}
	return DrawLayer;
}