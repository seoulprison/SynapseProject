// 파일 역할: 접촉한 액터가 피해 수신 인터페이스를 구현한 경우 피해를 전달하는 바닥이다.
// 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 접촉한 액터의 피해 수신 인터페이스에 피해를 전달하는 바닥이다.
// 연결해서 읽기: Mesh의 hit 이벤트가 OtherActor를 ICombatDamageable로 Cast하고 ApplyDamage를 호출한다.
// 구분할 점: 충돌 결과의 OtherActor는 빌린 참조다. 이 함수는 피격 액터를 생성하거나 보관하지 않는다.
// UE 타입 선언: UCLASS와 GENERATED_BODY는 UHT가 이 타입의 리플렉션 코드를 생성하도록 연결한다.
// UE 필드 선언: UPROPERTY가 붙은 UObject 참조는 GC가 추적한다. 편집/읽기 플래그는 에디터·BP 접근 조건을 정한다.
// UE 함수 선언: UFUNCTION은 함수의 리플렉션 등록용이다. BlueprintCallable과 BP 구현 이벤트의 책임은 다르다.
// 전방 선언은 타입 이름만 알린다. 헤더의 포인터 선언만으로 대상 객체가 만들어지지는 않는다.


#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CombatLavaFloor.generated.h"

class UStaticMeshComponent;
class UPrimitiveComponent;

// ==================================================
// 바닥 접촉과 피해 전달
// Mesh의 hit 이벤트가 OtherActor를 ICombatDamageable로 Cast하고 ApplyDamage를 호출한다.
// ==================================================
/** 접촉 시 피해 수신 인터페이스를 통해 피해를 주는 액터. */
// 학습 포인트: UCLASS의 abstract는 이 UE 타입을 직접 생성하는 용도로 쓰지 않게 하는 지정이다. C++ 순수 가상 함수 = 0과 다른 표기다.
UCLASS(abstract)
class ACombatLavaFloor : public AActor
{
	GENERATED_BODY()

	/** 바닥 메시. */
	UPROPERTY(
		VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* Mesh;

protected:
	/** 접촉할 때 줄 피해량. */
	UPROPERTY(EditAnywhere, Category = "Damage")
	float Damage = 10000.0f;

public:
	/** 생성자. */
	ACombatLavaFloor();

protected:
	/** 막힘 충돌 처리 함수. */
	UFUNCTION()
	void OnFloorHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	                FVector NormalImpulse, const FHitResult& Hit);
};
