// 파일 역할: 실제 지상 이동 거리를 누적해 보행/달리기/웅크림/착지 소리를 AI 청각 자극으로 전달한다.
// 실제 지상 이동 거리를 AI가 들을 수 있는 발소리 자극으로 전달한다.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SynapseMovementNoiseComponent.generated.h"

class ACharacter;
class USynapseHealthComponent;

UENUM(BlueprintType)
enum class ESynapseMovementNoiseGait : uint8
{
	Silent,
	Crouch,
	Walk,
	Run,
	Sprint
};

USTRUCT(BlueprintType)
struct FSynapseMovementNoiseProfile
{
	GENERATED_BODY()

	FSynapseMovementNoiseProfile() = default;

	FSynapseMovementNoiseProfile(float InHearingRange, float InStepDistance)
	    : HearingRange(InHearingRange), StepDistance(InStepDistance)
	{
	}

	// 0이면 해당 보행 소리를 끈다. 실제 감지 거리는 적의 청력 범위에도 제한된다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noise", meta = (ClampMin = "0.0", Units = "cm"))
	float HearingRange = 450.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noise", meta = (ClampMin = "1.0", Units = "cm"))
	float StepDistance = 140.0f;
};

UCLASS(ClassGroup = (Synapse), meta = (BlueprintSpawnableComponent))
class SYNAPSEPROJECT_API USynapseMovementNoiseComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USynapseMovementNoiseComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Noise")
	bool bNoiseEnabled = true;

	// 발소리가 발생한 순간의 범위와 로그를 보여준다.
	// 테스트할 때만 켜고, 평소에는 꺼 둔다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Noise|Debug")
	bool bDrawNoiseDebug = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Noise")
	FSynapseMovementNoiseProfile CrouchNoise = FSynapseMovementNoiseProfile(180.0f, 110.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Noise")
	FSynapseMovementNoiseProfile WalkNoise = FSynapseMovementNoiseProfile(450.0f, 140.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Noise")
	FSynapseMovementNoiseProfile RunNoise = FSynapseMovementNoiseProfile(900.0f, 180.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Noise")
	FSynapseMovementNoiseProfile SprintNoise = FSynapseMovementNoiseProfile(1400.0f, 220.0f);

	// 기존 입력이나 BP의 보행 enum 대신 실제 속도를 읽는다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Noise|Speed",
	          meta = (ClampMin = "0.0", Units = "cm/s"))
	float MinimumMoveSpeed = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Noise|Speed",
	          meta = (ClampMin = "0.0", Units = "cm/s"))
	float RunSpeedThreshold = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Noise|Speed",
	          meta = (ClampMin = "0.0", Units = "cm/s"))
	float SprintSpeedThreshold = 600.0f;

	UFUNCTION(BlueprintPure, Category = "Movement Noise")
	ESynapseMovementNoiseGait GetCurrentNoiseGait() const { return CurrentNoiseGait; }

	// 마지막 이동 샘플의 범위다. 정지·공중·사망 상태에서는 0이다.
	UFUNCTION(BlueprintPure, Category = "Movement Noise")
	float GetCurrentNoiseRange() const { return CurrentNoiseRange; }

	UFUNCTION(BlueprintPure, Category = "Movement Noise")
	int32 GetReportedNoiseCount() const { return ReportedNoiseCount; }

	// 착지 소리가 전달되는 최대 거리. 엔진 단위는 cm다.
	// 700cm는 시작용 설정값이며 플레이하면서 조정한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Noise|Landing",
	          meta = (ClampMin = "0.0", Units = "cm"))
	float LandingNoiseRange = 700.0f;

	// 작은 턱을 내려오는 동작까지 착지 소음으로 처리하지 않도록 한다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Noise|Landing",
	          meta = (ClampMin = "0.0", Units = "cm/s"))
	float MinimumLandingFallSpeed = 300.0f;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<ACharacter> CharacterOwner;

	UPROPERTY(Transient)
	TObjectPtr<USynapseHealthComponent> HealthComponent;

	UPROPERTY(VisibleInstanceOnly, Category = "Movement Noise")
	ESynapseMovementNoiseGait CurrentNoiseGait = ESynapseMovementNoiseGait::Silent;

	UPROPERTY(VisibleInstanceOnly, Category = "Movement Noise")
	float CurrentNoiseRange = 0.0f;

	UPROPERTY(VisibleInstanceOnly, Category = "Movement Noise")
	int32 ReportedNoiseCount = 0;

	FVector PreviousLocation = FVector::ZeroVector;
	float DistanceSinceStep = 0.0f;
	bool bPreviousSampleGrounded = false;

	void ResetNoiseSample();
	ESynapseMovementNoiseGait ResolveGait(float Speed) const;
	const FSynapseMovementNoiseProfile& GetProfile(ESynapseMovementNoiseGait Gait) const;

	// 착지 하면 현재 수직 속도가 0에 가까워질 수 있다.
	// 그래서 직전 공중 샘플의 하강 속도를 따로 기억한다.
	float PreviousFallingSpeed = 0.0f;

	// 착지 조건을 만족했을 때 AI청각에 소리를 전달한다.
	void ReportLandingNoise(const FVector& Location);
};