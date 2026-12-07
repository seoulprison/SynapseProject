// 파일 역할: 프로젝트 모듈 등록과 공통 로그 카테고리. 게임 규칙 자체가 아니라 엔진이 프로젝트 코드를 모듈로 찾도록
// 연결하는 진입부다. Copyright Epic Games, Inc. All Rights Reserved.

#include "SynapseProject.h"
#include "Modules/ModuleManager.h"

// ==================================================
// Primary Module Registration
// 엔진이 프로젝트의 기본 게임 모듈을 찾는 연결 지점이다. 플레이어 생성 함수가 아니다.
// ==================================================
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, SynapseProject, "SynapseProject");

// ==================================================
// Shared Logging Definition
// 헤더의 extern 선언에 대응하는 실제 로그 카테고리를 이 번역 단위에서 한 번 정의한다.
// ==================================================
DEFINE_LOG_CATEGORY(LogSynapseProject)