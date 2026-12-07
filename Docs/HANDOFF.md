# SynapseProject 작업 인계

## 최신: 미참조 에셋 삭제 + 참조 에셋 Content/_Assets 통합 (2026-12-07)

- 사용자 요청: 미참조 에셋 영구 삭제, 참조 에셋을 _Assets 한 폴더로 통합, 작업 부산물 .py/.ps1 삭제. 원본 폴더(Art·SourceAssets·ContentSource)는 그대로 둠(사용자 선택).
- 참조 기준: Cook 맵 5개(Lvl_TitleScreen/DormSlum/ZombieFight/HumanFight/BossFight), Config의 /Game 경로, C++ 하드코딩 경로에서 Asset Registry 하드+소프트 의존성을 따라간 전체 집합(맵 External Actor 포함).
- 삭제: 미참조 1,333개 패키지(약 4.0GB) 영구 삭제. 주요 대상 Pick_An_Carry 전체, AnimStarterPack, LevelPrototyping, ThirdPerson/Lvl_ThirdPerson, Synapse/Environments(PostwarCity·UnfinishedBuilding 맵 포함), Synapse/Enemies/Humans 일부 346개, 컷신 일부(HumanFightAbduction 등), Mannequins 일부. 프로젝트 안에 .py/.ps1 파일은 이미 없었음.
- 이동: 남은 모든 에셋을 Content/_Assets/<기존 폴더 구조>로 이동(맵 포함). 맵 External Actor/Object는 __ExternalActors__/_Assets/..., __ExternalObjects__/_Assets/... 로 이동 후 재저장. 리다이렉터 0개, _Assets 밖 에셋 0개. 전체 패키지 ResavePackages로 재저장 완료(21,033개 중 21,024 저장).
- 코드/설정: Source·Config의 /Game/ 경로 80곳을 /Game/_Assets/로 변경, Saved/Config 사용자 ini의 맵 경로도 변경. SynapseProjectEditor Win64 Development 빌드 성공.
- 실제 검증: 리다이렉트 없이 5개 게임 맵 로드 성공(BossFight WP 액터 3,766개 인덱싱), 맵별 External Actor/Object 파일 수 원본과 동일, 누락 의존성은 작업 전부터 없던 16개(Developers/joshuamarlow, Environment, ControlRig, Free_Scavenger 등)만 남음.
- 이번 작업으로 생긴 문제(수동 수정 필요):
  1. Lvl_BossFight, DerelictCorridor/Maps/BossRoom_Test 레벨 블루프린트의 "Cast To BP_HanSoraCharacter" 노드 대상 클래스가 비어 컴파일 오류. 레벨 블루프린트를 열어 해당 Cast 노드의 대상 클래스를 /Game/_Assets/Synapse/Characters/HanSora/BP_HanSoraCharacter로 다시 지정하고 컴파일·저장.
  2. /Game/Characters/UEFN_Mannequin/Animations/MotionMatchingData/Databases/Relaxed/PSD_Relaxed_Stand_Sprint_Turns(Pose Search DB, GameAnimationSample 원본) 1개 유실. 첫 이동 시도 중단 때 사라짐. 필요하면 GameAnimationSample에서 다시 Migrate해 _Assets/Characters/... 같은 위치에 넣을 것.
- 미확인: AM_AnimatedZombie_Death_1 몽타주에 스켈레톤 참조가 없음(작업 전부터였는지 확인 불가). PIE/패키징 플레이는 하지 않았음. 일부 에셋 내부의 contentImportPath 메타데이터에 옛 경로 문자열이 남아 있으나 참조가 아니므로 무해.
- 생성물: 빌드로 Binaries, Intermediate, DerivedDataCache가 다시 생김(전달 시 제외 가능).

## 최신: 프로젝트·에셋·코드 중심 정리 완료 (2026-10-14)

- 사용자 요청: Tools, 불필요한 캐시, 에이전트가 만든 작업 파일을 삭제하고 프로젝트·에셋·코드를 보존한다. 실제 소스와 폴더를 대조한 뒤 지정 경로만 정리했다. 재분석 가능한 링크/junction 없음 확인.
- 삭제: Tools, Binaries, Intermediate, DerivedDataCache, IDE 프로젝트 생성물(.sln/.slnx), .idea, .codex, 도구 플러그인 Plugins/Developer/RiderLink·Plugins/FunplayMCP, Build의 파일 순서 로그, Saved의 작업 백업·자동저장·쿠킹/스테이징·검증 캡처·충돌/일반 로그·임시 파일. Art/SourceAssets 내부의 작업 도구·로그·검증 보고서·프롬프트도 정리했다. 과거 Docs 스크립트·보고서·발표 자료·학습 문서를 삭제하고 인계 기록은 이 간단한 현황으로 대체했다.
- 프로젝트 변경: SynapseProject.uproject의 RiderLink·FunplayMCP 항목 두 개만 제거. 게임 Source/Config에 해당 플러그인 의존성 없음 확인. Config/FreeAssetDelivery.json과 Content/.gitignore는 과거 Git 전달 도구용 파일이라 삭제. README에 현재 필요한 파일과 재빌드 방법을 갱신했다.
- 보존: Source, 게임 Config, Content의 기존 모든 맵·에셋, Art/ContentSource/SourceAssets의 모델·이미지·음성·리깅/재질 데이터와 원본 메타데이터. Saved/Config의 사용자 설정·WorldState 및 Collections도 보존(SaveGames 폴더는 시작 시 없었음). AGENTS.md, .clang-format, .vsconfig 보존.
- 컷신 음성 원본/관련 메타데이터 25개는 Docs/CinematicSourceAudio와 Docs/VivianTransfer_20261013/CinematicSourceAudio에 기존 경로 그대로 보존했다. 에셋 재임포트 자료이므로 문서로 취급해 삭제하지 않았다.
- 실제 검증: 보존 파일 23,943개 삭제 전후 SHA256 비교에서 누락0/변경0. Audio/AudioManagerSubsystem.h도 동일(A6CC7591BA4562933D4524D433D3A606061F3EC39673AA164783D39DB8A10361). .uproject JSON 및 도구 플러그인 참조 제거 확인. 파일 길이 합계 약49.4→29.4GiB, 약20.0GiB 감소(디스크 할당량/압축량과 다름).
- 남은 정리 대상: Docs/Presentation_20261014는 파일0인 빈 폴더지만 다른 프로그램이 사용 중이라 삭제 실패. 두 차례 확인했으며 사용자 프로그램을 강제 종료하지 않았다. 사용 프로그램 종료 후 빈 폴더를 삭제할 수 있다. 그 외 계획 대상 잔존0. 검사 기록 생성의 PowerShell JSON 문자열 직렬화 오류는 수정 후 재검증하여 최종 오류0을 확인했다.
- 프로젝트 밖 C:/Users/user/Desktop/Packaged/Windows_20261014_Playable에서 실행 중인 게임은 보존했다. 이번 정리에서 게임·Rider·사용자 프로그램을 종료하지 않았다. 이번 정리에 사용한 스크립트와 임시 검사 JSON도 제거한다.
- Git 미사용. 현재 프로젝트와 바로 위 Synapse Project 폴더에 .git 없음. Git 초기화/설정/Commit/Push, ZIP 생성, 다른 컴퓨터로 복사/전달 없음.
- 이번 정리 후 빌드·에디터 실행·플레이는 수행하지 않았다. 다음 프로젝트 실행에는 UE5.8 게임 모듈 재빌드와 캐시 재생성이 필요하다. 다음 작업: .uproject 열기/필요한 IDE 프로젝트 파일 재생성, SynapseProjectEditor Win64 Development 빌드 및 직접 플레이 확인. 실행 시 캐시·로그·IDE 설정은 다시 생길 수 있다.

## 현재 게임 상태와 이전 검증의 범위

- 기본 시작 맵 Lvl_TitleScreen에서 Enter로 DormSlum 시작. 한소라 권총·탄약 맵 이동 유지, ZombieFight 세 웨이브 각10마리/총30마리/동시 상한4·2·3, 첫20마리 처치 시 철문 개방, 전체30마리 처치 시 Adam 상호작용. Adam 발 높이 보정과 배럴 위 M1911 위치+4cm 저장 상태 유지. HumanFight 목표 안내·의뢰인 포털 납치·BossFight 자연 종료/유물 획득/DEMO END 흐름 구현.
- 이전 작업에서는 native BlendStack 수정, 쿠킹 라벨 PAL_PlayableRuntime 및 보스 StateTree/시퀀스/무기 테이블 포함, Windows PSOPrecache.Components=0과 두 재질 수정 후 Editor/Game 빌드 및 Windows 패키징 성공을 기록했다. 자동 cooked Title/전체 진행 시험 성공은 teleport·무적·직접 피해 fixture를 포함한 검증이었다. 이번 정리 후 새 성공으로 간주하지 않는다.
- 물리 키로 전체 사격 전투 완주, 난이도·FPS·모든 외형/음향, 다른PC 실행은 미검증이다. 삭제된 과거 상세 보고서와 스크립트의 경로가 Source 주석/README에 남아 있을 수 있으나 게임 코드는 변경하지 않았다.
