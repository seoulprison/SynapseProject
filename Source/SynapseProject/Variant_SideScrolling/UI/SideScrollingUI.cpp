// 파일 역할: 횡스크롤 예제의 획득 개수를 보여주는 UI. 갱신 요청을 위젯 구현에 전달하는 선언을 제공한다.
// Copyright Epic Games, Inc. All Rights Reserved.
// 학습 안내: 횡스크롤 획득 개수 표시의 BP 갱신 지점을 선언한다.
// 연결해서 읽기: 게임 모드가 UpdatePickups를 호출하고 위젯 BP가 실제 표시 처리를 구현한다.
// 구분할 점: 현재 cpp는 include만 있다. BlueprintImplementableEvent의 native 본문은 여기에 추가되어 있지 않다.


// ==================================================
// 획득 개수 BP 표시 이벤트
// 게임 모드가 UpdatePickups를 호출하고 위젯 BP가 실제 표시 처리를 구현한다. 현재 cpp에는 별도의 native 함수 본문이 없다.
// ==================================================
#include "SideScrollingUI.h"
