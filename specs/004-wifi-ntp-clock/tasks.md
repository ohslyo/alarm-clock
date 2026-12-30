# Tasks: Wi-Fi NTP 時計表示

**Input**: Design documents from `/specs/004-wifi-ntp-clock/`

**Prerequisites**: plan.md、spec.md、research.md、data-model.md、contracts/

**Tests**: 日付・曜日変換のホスト側GoogleTestを含める。

**Organization**: 単一のP1ユーザーストーリーを独立した実装単位として構成する。

## Format: `[ID] [P?] [Story] Description`

- **[P]**: 異なるファイルであり、未完了タスクへの依存がない並列可能タスク
- **[Story]**: このタスクが属するユーザーストーリー（US1）
- 説明には実行対象のファイルパスを含める

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Wi-Fi設定と時刻処理の共通構成を準備する

- [x] T001 [P] `wifi_config.h.example`へSSIDとパスワードのプレースホルダー雛形を追加する
- [x] T002 [P] `.gitignore`へ実運用`wifi_config.h`を追加する
- [x] T003 [P] `clock_time.h`へ日本時間変換、日付・曜日、時刻整形の公開APIを定義する
- [x] T004 [P] `wifi_ntp.h`へcyw43_archとSNTPの実機APIを定義する
- [x] T005 [P] `tests/CMakeLists.txt`へ`tests/test_clock_time.cpp`と純粋時刻ソースを登録する

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: 実機非依存の時刻変換とテスト基盤を完成させる

**⚠️ CRITICAL**: このフェーズ完了前にユーザーストーリー実装へ進めない

- [x] T006 `clock_time.c`へUTCに9時間を加算する日本時間変換を実装する
- [x] T007 `clock_time.c`へ閏年を考慮した日付変換と`Mon`～`Sun`の曜日変換を実装する
- [x] T008 `clock_time.c`へ`yyyy/mm/dd(week)`と24時間制`hh:mm:ss`の整形を実装する
- [x] T009 `tests/test_clock_time.cpp`へUTC境界、閏年、曜日、時刻整形のGoogleTestを追加する
- [x] T010 ホストGoogleTestを実行し、純粋時刻処理がPico SDKなしで通過することを確認する

**Checkpoint**: ホストから利用できる日本時間・日付・曜日変換が準備完了

---

## Phase 3: User Story 1 - 電源投入後の時刻表示 (Priority: P1) 🎯 MVP

**Goal**: Wi-Fi接続、NTP時刻取得、接続状態表示、時刻・温湿度の継続表示を実装する

**Independent Test**: Wi-Fi利用可能環境で電源を投入し、接続中表示、30秒以内の時刻表示切り替え、1秒更新、温湿度継続表示を実機確認する

### Tests for User Story 1

- [x] T011 [P] [US1] `tests/test_clock_time.cpp`へUTCと日本時間の境界テストを追加する
- [x] T012 [P] [US1] `tests/test_clock_time.cpp`へ各曜日と閏年境界のテストを追加する

### Implementation for User Story 1

- [x] T013 [US1] `wifi_ntp.c`へ`cyw43_arch`（Background lwIP）とSNTP初期化を実装する
- [x] T014 [US1] `wifi_ntp.c`へ`ntp.nict.jp`設定とUTC取得を実装する
- [x] T015 [US1] `wifi_ntp.c`へ`wifi_config.h`からSSIDとパスワードを読んで接続する処理を実装する
- [x] T016 [US1] `CMakeLists.txt`へWi-Fi/SNTPライブラリと`wifi_ntp.c`/`clock_time.c`を登録する
- [x] T017 [US1] `alarm-clock.c`へ接続中表示、接続失敗表示、再試行、時刻表示切り替えを統合する
- [x] T018 [US1] `alarm-clock.c`へ温湿度表示をWi-Fi状態から独立した継続更新として統合する
- [x] T019 [US1] `alarm-clock.c`へ`yyyy/mm/dd(week)`と24時間制`hh:mm:ss`のOLED表示を追加する
- [x] T020 [US1] `alarm-clock.c`へ接続失敗時の約30秒再試行を追加する

**Checkpoint**: US1が単独で実機検証可能

---

## Phase 4: Polish & Cross-Cutting Concerns

**Purpose**: ビルド、テスト、設定安全性、実機確認を最終確認する

- [x] T021 Pico向けビルドを警告なしで実行し、Wi-Fi/SNTP依存を含む成果物を生成する
- [x] T022 ホストGoogleTestを再実行し、時刻変換テストを全件通過させる
- [x] T023 [P] リポジトリ検索で実運用SSIDとパスワードが検出されないことを確認する
- [x] T024 [P] `specs/004-wifi-ntp-clock/quickstart.md`の実機確認手順を実施し、接続中、時刻更新、温湿度継続、再試行を確認する

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**: 依存なし、直ちに開始可能
- **Foundational (Phase 2)**: Setup完了後、全ユーザーストーリーをブロック
- **User Story 1 (Phase 3)**: Foundational完了後に開始
- **Polish (Phase 4)**: US1完了後に開始

### Within Each User Story

- 時刻変換テストを実装前に追加し、失敗することを確認する
- 純粋時刻関数を実機Wi-Fi/SNTP処理より先に完成させる
- 接続・時刻取得を画面統合より先に完成させる
- 接続失敗時も温湿度更新を独立して維持する

### Parallel Opportunities

- T001～T005は異なるファイルで並列可能
- T011とT012は同じテストファイルを編集するため直列実施
- T023とT024は異なる確認として並列可能

---

## Implementation Strategy

### MVP First (User Story 1 Only)

1. Phase 1 Setupを完了
2. Phase 2 Foundationalを完了
3. Phase 3 User Story 1を完了
4. ホストテスト、Picoビルド、実機確認を実施
5. MVPを検証して完了判定

### Parallel Example: User Story 1

```text
T011: UTC境界テストをtests/test_clock_time.cppへ追加
T012: 曜日・閏年境界テストをtests/test_clock_time.cppへ追加
```

同じファイルへの同時編集が競合するため、実際の作業では直列化するか、テストケースを明確に分けて調整する。

## Notes

- すべてのタスクはチェックボックス、順序番号、該当ラベル、ファイルパスを含む
- 純粋時刻処理はPico SDKへ依存させない
- 実運用SSIDとパスワードは`wifi_config.h`へ置き、リポジトリへコミットしない

## Phase 5: Convergence

- [x] T025 `wifi_ntp.c`の切断時に再試行状態へ遷移し、約30秒ごとの再接続を再開する (FR-008, SC-005, partial)
