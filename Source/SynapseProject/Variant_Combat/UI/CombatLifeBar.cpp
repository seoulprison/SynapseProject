// 파일 역할: 전투 예제 체력바의 비율과 색상을 설정하는 위젯 인터페이스. 화면 구성은 연결된 위젯 구현이 담당한다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 전투 예제 체력 위젯의 BP 갱신 지점을 선언한다.
// 연결해서 읽기: 캐릭터와 적이 SetLifePercentage/SetBarColor를 호출하며 실제 표시 구현은 BP 이벤트에 있다.
// 구분할 점: 이 cpp에는 native 함수 본문이 없다. 비어 있는 cpp가 위젯 표시 로직이 없다는 뜻은 아니다.


// ==================================================
// 체력 비율·색상 BP 이벤트
// 캐릭터와 적이 SetLifePercentage/SetBarColor를 호출하며 실제 표시 구현은 BP 이벤트에 있다. 현재 cpp에는 별도의 native 함수 본문이 없다.
// ==================================================
#include "CombatLifeBar.h"
