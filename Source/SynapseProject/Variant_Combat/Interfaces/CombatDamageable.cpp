// 파일 역할: 전투 예제의 피해·회복·위험 예고·사망 처리 약속. 프로젝트 공용 체력 컴포넌트와는 별도의 예제 전투 방식이다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 피해·사망·회복·위험 통지의 전투 예제 계약이다.
// 연결해서 읽기: 캐릭터·적·상자·인형이 구현하고 공격자/용암 바닥은 ICombatDamageable로 호출한다.
// 구분할 점: UCombatDamageable과 ICombatDamageable은 서로 다른 선언이다. 이 계약은 SynapseHealthComponent와 별개다.


// ==================================================
// 피해·사망·회복·위험 통지 계약
// 캐릭터·적·상자·인형이 구현하고 공격자/용암 바닥은 ICombatDamageable로 호출한다. 현재 cpp에는 별도의 native 함수 본문이 없다.
// ==================================================
#include "CombatDamageable.h"

// 순수 가상 함수가 아닌 피해 수신 인터페이스 함수의 기본 구현을 여기에 추가할 수 있다.
