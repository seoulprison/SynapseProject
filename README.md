# SynapseProject

Unreal Engine5.8 C++ 프로젝트다. 현재 기본 시작 맵은 Lvl_TitleScreen이며 Enter로 DormSlum을 시작한다.

## 필요한 프로젝트 파일

`.uproject`, `Source`, `Config`, `Content`를 함께 보관한다. `Art`, `ContentSource`, `SourceAssets`는 원본 모델·음성·이미지와 제작 데이터이므로 함께 보관한다. `.clang-format`은 코드 형식, `.vsconfig`는 C++ 개발 환경 구성 자료다.

게임 에셋은 모두 `Content/_Assets`(`/Game/_Assets/...`) 아래에 기존 폴더 구조 그대로 모여 있다. 맵 External Actor는 `Content/__ExternalActors__/_Assets/...`에 있다.

컷신 음성 원본은 `Docs/CinematicSourceAudio`와 `Docs/VivianTransfer_20261013/CinematicSourceAudio`에도 남아 있다. 에셋 재임포트 경로를 유지하기 위해 보존했다.

도구 플러그인 RiderLink·FunplayMCP, 빌드 생성물, 캐시, 작업 스크립트와 과거 보고서를 정리했다. `.uproject`를 열면 게임 모듈 재빌드가 필요하고 캐시 재생성으로 첫 실행이 느릴 수 있다. `Saved/Config`·`Collections`·`SaveGames`의 사용자 데이터는 보존한다. 로그와 캐시는 실행 시 다시 만들어질 수 있다.

## 열기와 전달

UE5.8과 Visual Studio C++ 게임 개발 도구를 설치한 뒤 `SynapseProject.uproject`를 연다. 누락된 모듈 빌드 요청을 허용하거나 IDE에서 SynapseProjectEditor Win64 Development를 빌드한다. 필요한 IDE 프로젝트 파일은 `.uproject`의 프로젝트 파일 생성 기능으로 다시 만들 수 있다.

이 프로젝트는 Git을 사용하지 않고 폴더/ZIP으로 전달한다. 압축할 때 필수 프로젝트 폴더와 제작 원본을 포함하고 생성물·캐시는 제외한다. 이번 정리에서 다른PC 복사나ZIP 생성은 수행하지 않았다.

[기능별 코드 안내](Source/SynapseProject/README.md), [적 코드 읽는 순서](Source/SynapseProject/Enemy/README.md), [최신 인계](Docs/HANDOFF.md)를 참고한다.
