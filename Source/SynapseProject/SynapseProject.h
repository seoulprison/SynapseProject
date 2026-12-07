// 파일 역할: 프로젝트 모듈 등록과 공통 로그 카테고리. 게임 규칙 자체가 아니라 엔진이 프로젝트 코드를 모듈로 찾도록
// 연결하는 진입부다. 선언을 읽은 뒤 같은 이름의 .cpp에서 구현을 따라가면 호출 조건과 처리 순서를 확인할 수 있다.
// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

// ==================================================
// Shared Logging Declaration
// 다른 cpp가 같은 카테고리 이름으로 로그를 남길 수 있게 선언한다.
// ==================================================
// 이 매크로는 UObject 클래스 등록이 아니다. 실제 정의는 SynapseProject.cpp의 DEFINE_LOG_CATEGORY다.
/** 프로젝트 전반에서 사용하는 기본 로그 카테고리. */
DECLARE_LOG_CATEGORY_EXTERN(LogSynapseProject, Log, All);