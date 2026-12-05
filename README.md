# BossRush

## ※※ 현재 각 폴더는 구조 잡기용 .gitkeep 파일이 있습니다. ※※ 

## ※※해당 폴더에 파일이 추가되면 .gitkeep 파일은 삭제해주세요 ※※

4인 협동 보스러시 TPS (3인칭 숄더뷰, 리슨 서버). UE 5.5, C++ 모듈 `BossRush` 하나.

## 처음 받는 방법

1. Git과 [Git LFS](https://git-lfs.com)를 설치하고, 한 번만 실행합니다.
   ```
   git lfs install
   ```
2. **ZIP으로 받지 말고 clone합니다.** ZIP에는 LFS 파일(.uasset, .umap)이 빠져 있습니다.
   ```
   git clone <레포 주소>
   git switch Develop
   ```
   GitHub Desktop이나 Fork를 써도 됩니다. 둘 다 LFS를 지원합니다.
3. `BossRush.uproject` 우클릭 → **Generate Visual Studio project files** → `BossRush.sln`을 열어 `BossRushEditor` / `Development Editor`로 빌드합니다.
4. **각자 새 프로젝트를 만들어 파일을 복사해 넣지 않습니다.** 항상 이 레포를 clone한 프로젝트에서 작업합니다.

## 브랜치

| 브랜치 | 용도 |
|---|---|
| `main` | 배포·마일스톤용. 보호됨 (PR + 승인 1개, 직접 push 금지) |
| `Develop` | 통합 브랜치. 기능 브랜치의 PR 대상 |
| `feature/<파트>/<주제>` | 기능 작업 (예: `feature/Boss/Phase-System`) |
| `fix/<파트>/<주제>` | 버그 수정 |
| `hotfix/<주제>` | main 긴급 수정 |

- 파트 이름: `Core`, `Player`, `Combat`, `Boss`, `Loot`, `UI`, `Level`
- 새 작업은 최신 Develop에서 분기하고, 처음 push할 때 업스트림을 지정합니다.
  ```
  git fetch origin
  git switch -c feature/<파트>/<주제> origin/Develop
  git push -u origin feature/<파트>/<주제>
  ```
- PR은 **Develop 대상**으로 엽니다. 공유 브랜치(`main`, `Develop`)에 강제 push하지 않습니다.

## 커밋

- 형식: `[태그] 한국어 요약` (예: `[Feat] 보스 페이즈 전환 추가`)
- 태그: `[Feat]` 기능, `[Fix]` 버그, `[Refactor]` 구조 개선, `[Core]` 공용 코드, `[Asset]` 에셋, `[Config]` 설정, `[Docs]` 문서
- 한 커밋에는 한 작업만 넣습니다.
- `git add -A` / `git add .` 대신 변경 파일을 확인하고 필요한 것만 add합니다.
- 실험하느라 바꾼 값(거리, 속도, 디버그 표시 등)은 커밋 전에 되돌립니다.
- 줄바꿈만 바뀐 파일이 보이면 `git diff --ignore-cr-at-eol`로 실제 변경을 확인합니다.

## 에셋과 충돌 방지

`.uasset`과 `.umap`은 병합이 안 됩니다. 두 사람이 같은 에셋을 동시에 고치면 한쪽 작업이 사라집니다.

- 파트마다 자기 폴더만 고칩니다. 다른 파트와는 `Types/`, `Interfaces/`, Core 이벤트로 연결합니다.
- 테스트 맵은 파트별로 `Content/Maps/Test/L_Test_<파트>`에 둡니다. 공용 맵(허브, 아레나)은 UI / Level 담당만 수정합니다.
- 개인 실험은 `Content/Developers/<이름>/`에서 합니다. 이 폴더는 커밋되지 않습니다.
- 마켓 에셋은 `Content/External/`에 두고 직접 수정하지 않습니다. 필요하면 복제해서 파트 폴더에서 고칩니다.
- `Config/DefaultEngine.ini`, `BossRush.uproject`, `Build.cs`는 Core 담당만 고칩니다. 필요하면 요청합니다.
- pull 하기 전에 에디터를 닫습니다. `Source/`가 바뀌었으면 다시 빌드합니다.

## Git LFS

`.gitattributes`에 따라 다음 파일은 LFS로 올라갑니다: `uasset`, `umap`, `uexp`, `ubulk`, 3D(`fbx`, `obj`, `blend` 등), 이미지(`png`, `jpg`, `tga`, `psd`, `hdr`, `exr` 등), 사운드(`wav`, `mp3`, `ogg`, `flac`), 영상(`mp4`, `webm`, `mov`), 폰트(`ttf`, `otf`), 압축(`zip`, `7z`, `rar`).

목록에 없는 큰 파일은 올리기 전에 Core 담당에게 확인합니다.

## 폴더 구조

```
Source/BossRush/
  Types/        공용 enum·구조체
  Interfaces/   Damageable, Interactable
  Core/         GameMode, GameState, PlayerState, Controller, CharacterBase
  Rush/         러시 흐름, 준비 체크, 세션, 저장
  Player/       3인칭 캐릭터, 카메라, 조준, 입력
  Combat/       무기, 사격, 피해 계산, 부위·약점 판정
  Boss/         보스·잡몹, AI, 페이즈·패턴, 오브젝트 풀
  Loot/         아이템, 드롭, 인벤토리, 능력치, 강화
  UI/           HUD, 정비·결과·인벤토리 화면

Content/
  Core/ Player/ Combat/ Boss/ Loot/ UI/   파트별 블루프린트
  Data/<파트>/                            DataAsset(DA_), DataTable(DT_)
  Maps/                                   L_Hub, L_Arena_01, L_Arena_02
  Maps/Test/                              L_Test_<파트>
  External/                               마켓 에셋
```

## 코드 규칙

- C++ 클래스 접두사: `HB` (임시)
- 게임 규칙은 서버 권한. 클라이언트 요청은 Server RPC로 보내고 서버가 다시 확인합니다.
- 소스 인코딩은 UTF-8 (`.editorconfig`에 지정).
