# 적 코드의 기능과 읽는 순서

여러 `.cpp`가 같은 클래스의 기능별 구현을 담당한다. Blueprint 클래스·노출 속성·저장된 설정은 기존 헤더가 관리한다.

## 인간 AI: 행동 결정

[AIController.h](Human/SynapseHumanEnemyAIController.h)는 상태 번호, 감지/의심/전술 설정과 실행 중 기억을 선언한다. `UpdateBehaviour`는 **시야 갱신 → 의심 계산 → 경직/재장전 대기 → 상태 실행** 순서로 판단한다.

| 파일 | 관장하는 기능 |
|---|---|
| [AIController.cpp](Human/SynapseHumanEnemyAIController.cpp) | 빙의·종료·사망 이벤트, 상태 전환, 반복 판단 순서 |
| [Perception.cpp](Human/SynapseHumanEnemyAIController_Perception.cpp) | 시야/청각, 발견 조건, 마지막 목격 위치·이동 방향, 총성 단서 |
| [Suspicion.cpp](Human/SynapseHumanEnemyAIController_Suspicion.cpp) | 거리·웅크림·경과시간에 따른 의심도와 발견 결정 |
| [Movement.cpp](Human/SynapseHumanEnemyAIController_Movement.cpp) | 순찰, 단서/목격 지점 이동, 재시도·시간 제한 |
| [Search.cpp](Human/SynapseHumanEnemyAIController_Search.cpp) | 수색 후보 평가, 이동과 도착 후 관찰 |
| [Combat.cpp](Human/SynapseHumanEnemyAIController_Combat.cpp) | 소총 거리·조준·사선·발사 결정, 기존 근접 경로 보존 |
| [Tactics.cpp](Human/SynapseHumanEnemyAIController_Tactics.cpp) | 아군 사선, 후퇴, 엄폐/재장전 재배치 |
| [Debug.cpp](Human/SynapseHumanEnemyAIController_Debug.cpp) | 개발용 상태·의심도·시야·단서 표시 |

청각은 소리가 발생한 위치를 단서로 전달한다. 현재 AI는 소총 공격을 요청하고 캐릭터가 탄약 소비·피해를 실행한다. 근접 상태 번호와 함수는 저장 호환용이며 현재 소총 추적에서는 새 근접 공격을 시작하지 않는다. HumanFight의 별도 의심 유지/전투 정책은 `OnPossess`에서 함께 확인한다.

## 인간 캐릭터: 전투 실행

[Character.h](Human/SynapseHumanEnemyCharacter.h)는 소총·탄약·재장전·피격/사망 음성과 애니메이션 전달값을 선언한다.

| 파일 | 관장하는 기능 |
|---|---|
| [Character.cpp](Human/SynapseHumanEnemyCharacter.cpp) | 컴포넌트 생성·시작, 반동·탄창·재장전 단계의 시간 갱신 |
| [Rifle.cpp](Human/SynapseHumanEnemyCharacter_Rifle.cpp) | 소총 동작, 눈/총구/아군 사선 검사, 발사·탄약·총성·피해 |
| [Animation.cpp](Human/SynapseHumanEnemyCharacter_Animation.cpp) | 재장전 진행도, 탄창/왼손 위치, 손목과 조준 각도 |
| [Combat.cpp](Human/SynapseHumanEnemyCharacter_Combat.cpp) | 경직·피해 단서, 사망 정리·래그돌 예약 |
| [HitEffects.cpp](Human/SynapseHumanEnemyCharacter_HitEffects.cpp) | 실제 PointDamage 명중 위치의 혈흔 |
| [Voice.cpp](Human/SynapseHumanEnemyCharacter_Voice.cpp) | 신음 간격·중복/직전 반복 제한, 사망 음성1회 |
| [RifleAnimInstance.cpp](Human/SynapseHumanRifleAnimInstance.cpp) | 이동 포즈와 반동·조준·양손 애니메이션 보정 |
| [MetaHumanCharacter.cpp](Human/SynapseMetaHumanEnemyCharacter.cpp) | 전투 몸과 자식 외형 동기화, 피부 마스크·총구 외형 |
| [EncounterManager.cpp](Human/SynapseHumanEncounterManager.cpp) | 실제 체력 사망 집계, 남은 수량·전투 완료 |

참고: [이동 소음](../Components/SynapseMovementNoiseComponent.cpp), [적 AI 학습 문서](../../../Docs/Study/06_Enemy_AI_KO.md).

## 좀비 웨이브와 풀

[WaveTrigger.h](Zombie/SynapseZombieWaveTrigger.h)는 변종 roster·수량·동시 생존 상한·활성화 좌표와 컷신/NPC 연결을 선언한다.

| 파일 | 관장하는 기능 |
|---|---|
| [WaveTrigger.cpp](Zombie/SynapseZombieWaveTrigger.cpp) | 시작/종료, 플레이어 진입, 활성화 타이머와 이벤트 해제 |
| [Pool.cpp](Zombie/SynapseZombieWaveTrigger_Pool.cpp) | roster 검증·정확한 수량 순서, 풀 생성·활성화·집계·재사용 |
| [Spawning.cpp](Zombie/SynapseZombieWaveTrigger_Spawning.cpp) | 거리·가림·간격·캡슐 공간·완전한 Nav 경로와 에디터 Nav 재생성 |
| [Story.cpp](Zombie/SynapseZombieWaveTrigger_Story.cpp) | 도입 종료 후 허용, 선행 웨이브 완료, 완료 NPC 숨김/복구 |
| [PooledCharacter.cpp](Zombie/SynapsePooledZombieCharacter.cpp) | 동일 인스턴스의 전투 초기화·강제 추적·사망 표시·풀 반환 |

`BeginPlay` 순서는 설정 검사 → 클래스 순서 구성 → 풀 생성 및 배치 좀비 숨김 → 겹침 등록 → 스토리 잠금이다. 풀은 최대24마리이며, `PlacedZombies`도 같은 `MaxActiveZombies` 상한에 포함한다. 두 목록을 번갈아 활성화하고 모두 등장·처치된 뒤에만 완료를 알린다. `SpawnLocations`는 골목의 월드 좌표이며 Nav 지면에 투영한 뒤 각 변종의 캡슐 높이를 더한다. 가림 또는 카메라 시야 밖, 거리·간격·충돌·완전한 경로를 검사한다. `ResetWave`는 마지막 풀 시체까지 반환된 후에만 허용한다.

ZombieFight는 ThirdPerson에 있는 **AnimatedZombie, ZombieMutant, ZombieMutant2, DeadManX, SiameseTwins 5종**을 모두 사용한다. 최신 요청의 웨이브당10~15마리에 맞춰 세 웨이브를 각각 **10마리(배치4 + 풀6)**로 재분배했다. 세 웨이브30마리 전원 처치 후 Adam NPC를 허용하며, 동시 활성 상한은 각각4/2/3마리다. 기존 배치 좀비12개는 삭제하지 않고 세 웨이브에4개씩 연결했다. 모든 등장 캐릭터는 감지 거리/시야를 기다리지 않고 플레이어를 추적한다.

[ZombieWaveGate](../World/SynapseZombieWaveGate.h)는 중간 철문의 기존 두 문짝을 제어한다. 첫10마리와 중간10마리를 모두 처치해야1.8초 동안 문을 열며, 완전히 열린 뒤 통로 충돌을 해제한다. 마지막 적이 남아 있거나 아직 대기 중인 적이 있으면 닫힌 상태를 유지한다. 웨이브 초기화 후 재잠금도 지원한다. 과거60마리 기준 기록: [철문/재질 검증](../../../Docs/ZOMBIE_WAVE_GATE_20261014_KO.md). 최신 수량 변경: [웨이브당10마리](../../../Docs/ZOMBIE_WAVES_TEN_20261014_KO.md). 이전 권총 유지 구현: [좀비 절반·권총 유지](../../../Docs/ZOMBIE_HALF_PISTOL_TRAVEL_20261014_KO.md).

[Character_Voice.cpp](Common/Character/SynapseEnemyCharacter_Voice.cpp)는 등장 울음과 비치명 피격 신음을 공간 음향으로 재생한다. 변종마다 등장3개/피격3개를 사용하고 개체 피치를 변형한다. 피격음은 등장음을 끊고 짧은 반복/동시 재생을 제한한다. 인간 적의 전용 Voice 구현은 그대로 사용한다. [Reactions.cpp](Common/Character/SynapseEnemyCharacter_Reactions.cpp)는 피격 중 경로/속도/이동을 정지하고 몽타주 종료 후 복구하며, 연속 피격의 이전 종료 콜백으로 잠금이 먼저 풀리지 않도록 처리한다.

## 공통 적과 데모고르곤

공통 적은 [Character.h](Common/Character/SynapseEnemyCharacter.h) → [Combat.cpp](Common/Character/SynapseEnemyCharacter_Combat.cpp) → [AIController.h](Common/AI/SynapseEnemyAIController.h) → [Chase.cpp](Common/AI/SynapseEnemyAIController_Chase.cpp) 순서로 읽는다. 캐릭터는 체력·피격·공격·사망, AI는 감지·목표·이동 판단을 담당한다.

보스는 [Boss.h](Demogorgon/Boss/SynapseDemogorgonBoss.h)와 [Boss.cpp](Demogorgon/Boss/SynapseDemogorgonBoss.cpp)에서 시작해 `Combat/`의 공격, `State/`의 상태·잠복·패배, `Presentation/`의 표현/음향/풀, `AI/`의 StateTree 조건/작업을 읽는다. 설정은 [Definition.h](Demogorgon/Data/SynapseDemogorgonDefinition.h)와 [BalanceRow.h](Demogorgon/Data/SynapseDemogorgonBalanceRow.h)가 관리한다.

참고: [StateTree](../../../Docs/Study/07_Boss_StateTree_KO.md), [공격/풀링](../../../Docs/Study/08_Boss_Attacks_Pooling_KO.md).

## 형식과 주석

루트 `.clang-format`은 탭4칸·Allman 중괄호·긴 에셋 경로/문자열·include 순서를 유지한다. 파일의 `파일 역할`은 책임, 함수의 `기능`은 수행 내용을 설명한다. 내부 주석은 이벤트 순서·단서 기억·아군 사선·풀 반환처럼 놓치기 쉬운 이유를 설명한다. 형식 정리를 위해 Blueprint 식별자·enum 번호·설정값을 바꾸지 않는다.
