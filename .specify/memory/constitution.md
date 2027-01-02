<!--
- Sync Impact Report:
- - Version change: 1.6.0 -> 1.7.0
- Modified principles: Development Workflow
- Added sections: none
- Removed sections: none
- Follow-up TODOs: none
-->

# alarm-clock Constitution

## Core Principles

### I. C and Pico SDK

Application implementation MUST use C and the Pico SDK. Raspberry Pi Pico 2 W-specific behavior
MUST use the APIs and conventions provided by the Pico SDK, with new dependencies justified before
addition. This keeps the project aligned with the learning goals and avoids unnecessary abstraction.

### II. Small, Incremental Implementation

Every change MUST be decomposed into the smallest coherent increment that has a clear learning
objective and a demonstrable result. Features MUST NOT be implemented in large unverified batches;
each increment MUST preserve a buildable project state and enable focused review.

### III. Hardware-Verified Stages

Each implementation stage MUST include a concrete check on Raspberry Pi Pico 2 W hardware. The
stage MUST define what to observe or measure, and completion is recorded only after that hardware
check passes. A build-only result does not satisfy a hardware verification stage.

### IV. Warning-Free Build Gate

A change is complete only when it builds successfully with the Pico SDK without compiler or linker
warnings. The build MUST be rerun after the relevant source and configuration changes, and warnings
MUST be treated as defects rather than accepted as noise. Existing warnings are not waived by this
constitution.

### V. Secrets Never Enter the Repository

Wi-Fi credentials and all other secrets MUST remain outside the repository. Configuration containing
secrets MUST use an ignored local mechanism or a non-secret template, and committed files MUST NOT
contain passwords, tokens, keys, or environment-specific credentials. This rule applies to source,
examples, build files, and documentation.

### VI. Documentation Language

仕様書、計画書、タスク、チェックリスト、報告はすべて日本語で記述しなければならない。コードの識別子、
ファイル名、コマンド名、API名などの技術識別子は英語のままにし、本文の説明は日本語で記述する。
この原則により、学習者がプロジェクトの判断と進行状況を一貫して理解できる状態を保つ。

### VII. Host-Side GoogleTest

実機に依存しない判定ロジック等のコードは、ホスト側でGoogleTestを使用してテストしなければならない。
テストは `tests/` 以下に配置し、`tests/CMakeLists.txt` を独立したCMakeプロジェクトとして構成しなければ
ならない。ルートの `CMakeLists.txt`にはテストに関する記述を一切追加してはならない。ホスト側テストの
ビルドは `tests/` を起点に別ディレクトリで行い、Pico向けビルドと完全に分離しなければならない。
GoogleTestはCMakeの`FetchContent`で取得しなければならない。実機依存の動作については無理にホスト
テスト対象を作成せず、実機で確認する。

### VIII. Source and Test Comments

ソースコードとテストコードのコメントは、日本語または英語で記述しなければならない。英語の方が内容を
明確に伝えられる場合は英語を使用してよい。コメントは処理内容の単純な言い換えを避け、「なぜそうするのか」
「なぜその値なのか」を説明しなければならない。すべての関数定義の直前には、関数の目的、各引数の意味、
戻り値の意味、処理の先頭で行う理由を記述しなければならない。処理の先頭には、当該処理ブロックが何を
達成するために存在するかを簡潔に記述しなければならない。公開関数はヘッダ側にも用途、引数、戻り値を
記述しなければならない。
すべての `if`、`else if`、`else`、`for`、`while` の各制御ブロックの直前には、そのブロックが何を判定、
繰り返し、または分岐させるのかを記述しなければならない。制御ブロックの本文が複数段階で構成される場合は、
各段階の目的も本文内の対応位置に記述しなければならない。

### IX. Shared Resource Initialization

共有資源（I2Cバス、GPIO、タイマなど）の初期化は、個別の機器ドライバの中に置いてはならない。
バスやピンの初期化は専用モジュールに分離し、機器ドライバは初期化済みのバスを受け取って使用しなければならない。
ピン割り当ては1か所に集約し、各ドライバに散らしてはならない。初期化の順序はmain側で明示しなければならない。

## Technology Constraints

The project MUST target Raspberry Pi Pico 2 W and use C11 where supported by the Pico SDK. Build
configuration MUST remain compatible with the project's CMake and Pico SDK toolchain. Generated
artifacts and local SDK/toolchain files MUST NOT be committed unless explicitly required by the
project and safe to distribute.

## Development Workflow

修正指示を受けた実装者は、変更を開始する前に対象範囲、前提、完了条件を整理し、指示との認識に曖昧さ、
複数解釈、既存設計との矛盾がある場合は、ユーザーとすり合わせを行わなければならない。実装者は推測で
変更を進めず、認識が一致したことを確認してから実装へ進む。すり合わせでは、変更対象のファイル、想定する
動作、確認方法、未決事項を明示しなければならない。指示の意図が明確で認識のずれがない場合は、すり合わせ
の確認を省略してよい。

Each stage MUST have: (1) a small implementation scope, (2) an expected hardware behavior, and
(3) a clean Pico SDK build with no warnings. Before a stage is considered complete, the implementer
MUST perform the hardware check and confirm the build result. Review MUST verify that the stage
matches these gates and that no secret material was introduced.

## Governance

This constitution supersedes informal project practices. Amendments require a documented rationale,
an update to the constitution version and dates, and a review of every affected principle or
workflow. Compliance MUST be checked during implementation review and at each stage completion.

Version numbers follow Semantic Versioning: MAJOR for incompatible governance or principle changes,
MINOR for new or materially expanded principles or sections, and PATCH for clarifications or
non-semantic refinements. The ratification date records initial adoption; the last amended date
records the latest approved change.

**Version**: 1.7.0 | **Ratified**: 2026-12-30 | **Last Amended**: 2027-01-02
