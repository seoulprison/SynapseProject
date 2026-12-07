// 파일 역할: 체력 비율을 받아 원호 형태의 HUD를 직접 그린다. 체력의 증감이나 사망 판정은 체력 컴포넌트의 역할이다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SynapseHUDWidget.generated.h"

// PlayerController가 생성한다. 체력 비율은 델리게이트 경로로 받고 권총 상태는 NativeTick에서 소유 Pawn을 조회한다.
UCLASS()
class SYNAPSEPROJECT_API USynapseHUDWidget : public UUserWidget
{
	GENERATED_BODY()
	friend class FSynapseWeaponBalanceTest;

public:
	USynapseHUDWidget(const FObjectInitializer& ObjectInitializer);
	UFUNCTION(BlueprintCallable, Category = "HUD|Health")
	// 체력 비율: 유한한 값을 0~1로 제한하고 실제 변경이 있을 때만 다시 그리기를 요청한다.
	void SetHealthRatio(float InHealthRatio);

	// 실제 피해 이벤트에서만 호출한다. 초기 빙의/회복은 피격으로 표시하지 않는다.
	UFUNCTION(BlueprintCallable, Category = "HUD|Health")
	void NotifyHealthDamage(float DamageRatio);

	UFUNCTION(BlueprintPure, Category = "HUD|Health")
	float GetDamageVignetteOpacity() const { return DamageVignetteOpacity; }

	UFUNCTION(BlueprintPure, Category = "HUD|Health")
	float GetHealthRatio() const { return HealthRatio; }

private:
	// ── 그리기에 사용하는 에셋과 표시용 값 ──
	// UPROPERTY의 재질 참조를 유지하고 FSlateBrush는 그 재질을 사용해 아이콘을 그리는 설정 값이다.
	UPROPERTY()
	TObjectPtr<class UMaterialInterface> PistolIconMaterial;
	FSlateBrush PistolIconBrush;
	bool bShowPistol = false;
	int32 DisplayedAmmo = 0;
	int32 DisplayedMagazineCapacity = 0;
	// 화면에 표시할 체력 비율
	UPROPERTY(Transient)
	float HealthRatio = 1.0f;

	UPROPERTY(Transient)
	TObjectPtr<class UTexture2D> DamageVignetteTexture;
	FSlateBrush DamageVignetteBrush;
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Health", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float LowHealthThreshold = 0.6f;
	UPROPERTY(Transient)
	float LowHealthSeverity = 0.0f;
	UPROPERTY(Transient)
	float HeartbeatPhase = 0.0f;
	UPROPERTY(Transient)
	float DamageFlash = 0.0f;
	UPROPERTY(Transient)
	float DamageVignetteOpacity = 0.0f;
	void CreateDamageVignetteTexture();

protected:
	virtual void NativeConstruct() override;
	// ── UMG/Slate가 호출하는 갱신과 그리기 ──
	// const NativePaint도 OutDrawElements 참조에 그리기 명령을 추가할 수 있다. const는 이 위젯 멤버 수정의 제한이다.
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	// 체력 표시: 화면 오른쪽 아래의 원호를 선분으로 나누어 배경과 남은 체력을 그린다. 체력이 25% 이하이면 붉은색으로
	// 표시한다.
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	                          const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
	                          const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
};