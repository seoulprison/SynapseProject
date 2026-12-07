// 파일 역할: 액터를 활성화·비활성화·반전할 수 있다는 공통 인터페이스. 생성기나 게임 장치를 서로 느슨하게 연결한다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 액터의 토글·활성화·비활성화 계약이다.
// 연결해서 읽기: UCombatActivatable은 UE 리플렉션 타입이고 ICombatActivatable은 C++ 호출 계약이다.
// 구분할 점: 인터페이스 포인터는 대상 구현의 해당 계약에 접근한다. 컴포넌트 소유권이나 생성 결과를 뜻하지 않는다.


// ==================================================
// 토글·활성화·비활성화 계약
// UCombatActivatable은 UE 리플렉션 타입이고 ICombatActivatable은 C++ 호출 계약이다. 현재 cpp에는 별도의 native 함수 본문이 없다.
// ==================================================
#include "CombatActivatable.h"
