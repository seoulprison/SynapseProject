// 파일 역할: 애니메이션 알림에서 공격 충돌·연속 공격·차지 검사를 요청하기 위한 인터페이스다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 공격자의 타격 검사·콤보·차지 검사 계약이다.
// 연결해서 읽기: UCombatAttacker는 UE 리플렉션 타입이고 ICombatAttacker를 캐릭터/적/AnimNotify가 연결 고리로 사용한다.
// 구분할 점: 순수 가상 함수 = 0은 구현을 요구하는 C++ 문법이다. 인터페이스 자체에 공격 규칙 구현은 없다.


// ==================================================
// 타격·콤보·차지 요청 계약
// UCombatAttacker는 UE 리플렉션 타입이고 ICombatAttacker를 캐릭터/적/AnimNotify가 연결 고리로 사용한다. 현재 cpp에는 별도의 native 함수 본문이 없다.
// ==================================================
#include "CombatAttacker.h"
