# Tasks: 日本の祝日表示

**Input**: Design documents from `/specs/005-japan-holiday-display/`

**Prerequisites**: plan.md、spec.md、research.md、data-model.md、contracts/

**Tests**: 日付抽出、祝日判定、次祝日までの日数のホスト側GoogleTestを含める。

**Organization**: 単一のP1ユーザーストーリーを独立した実装単位として構成する。

## Format: `[ID] [P?] [Story] Description`

- **[P]**: 異なるファイルであり、未完了タスクへの依存がない並列可能タスク
- **[Story]**: このタスクが属するユーザーストーリー（US1）
- 説明には実行対象のファイルパスを含める

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: HTTPS通信、祝日ロジック、証明書設定の共通構成を準備する

- [X] T001 [P] `mbedtls_config.h`を新設し、Pico SDKのALTCP/Mbed TLSに必要な機能を有効化する
- [X] T002 [P] `lwipopts.h`へALTCP、TLS、Mbed TLS連携の設定を追加する
- [X] T003 [P] `root_ca.h`へholidays-jp接続検証用のルートCA証明書を埋め込む
- [X] T004 [P] `holiday_logic.h`へ日付抽出、祝日判定、次祝日計算の純粋関数APIを定義する
- [X] T005 [P] `holidays_jp.h`へHTTPS取得と年次更新の実機APIを定義する
- [X] T006 [P] `tests/CMakeLists.txt`へ`tests/test_holiday_logic.cpp`と純粋祝日ロジックを登録する

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: 実機非依存の祝日抽出・判定を完成させる

**⚠️ CRITICAL**: このフェーズ完了前にユーザーストーリー実装へ進めない

- [X] T007 `holiday_logic.c`へ`yyyy-mm-dd`形式の日付文字列抽出を実装する
- [X] T008 `holiday_logic.c`へ指定日が祝日か判定する純粋関数を実装する
- [X] T009 `holiday_logic.c`へ今日より後の次祝日までの日数計算を実装する
- [X] T010 `tests/test_holiday_logic.cpp`へ通常日、祝日、年またぎ、データなしのGoogleTestを追加する
- [X] T011 ホストGoogleTestを実行し、祝日抽出・判定・日数計算がPico SDKなしで通過することを確認する

**Checkpoint**: ホストから利用できる祝日純粋ロジックとテスト基盤が準備完了

---

## Phase 3: User Story 1 - 祝日情報の表示 (Priority: P1) 🎯 MVP

**Goal**: 当年・翌年の祝日データをTLSで取得し、時計・温湿度表示を維持しながら祝日情報をOLEDへ表示する

**Independent Test**: NTP時刻取得後に祝日API取得が開始され、祝日なら`holiday`、祝日でなければ`next holiday: Nd`が表示されることを実機確認する

### Tests for User Story 1

- [X] T012 [P] [US1] `tests/test_holiday_logic.cpp`へ次祝日までの日数境界テストを追加する
- [X] T013 [P] [US1] `tests/test_holiday_logic.cpp`へ年またぎの祝日検索テストを追加する

### Implementation for User Story 1

- [X] T014 [US1] `holidays_jp.c`へ`pico_lwip_mbedtls`と`pico_mbedtls`を使うTLS取得処理を実装する
- [X] T015 [US1] `holidays_jp.c`へルートCA証明書検証とSNIホスト名設定を実装する
- [X] T016 [US1] `holidays_jp.c`へ当年と翌年の祝日API取得と取得件数集計を実装する
- [X] T017 [US1] `holidays_jp.c`へ取得失敗時に前回祝日データを維持する処理を実装する
- [X] T018 [US1] `CMakeLists.txt`へ`pico_lwip_mbedtls`、`pico_mbedtls`、祝日モジュールを登録する
- [X] T019 [US1] `alarm-clock.c`へNTP時刻取得後の祝日取得開始を統合する
- [X] T020 [US1] `alarm-clock.c`へ正常取得後24時間、失敗後約5分の再取得スケジュールを統合する
- [X] T021 [US1] `alarm-clock.c`へ祝日取得件数と次の祝日の日付をシリアル出力する処理を統合する
- [X] T022 [US1] `alarm-clock.c`へ日付と時刻の間の`holiday`または`next holiday: Nd`表示を統合する
- [X] T023 [US1] `alarm-clock.c`へ祝日取得中・失敗中も時計と温湿度表示を継続する処理を統合する

**Checkpoint**: US1が単独で実機検証可能

---

## Phase 4: Polish & Cross-Cutting Concerns

**Purpose**: TLS、祝日取得、表示、ビルド、テストを最終確認する

- [X] T024 Pico向けビルドを警告なしで実行し、TLS/祝日依存を含む成果物を生成する
- [X] T025 ホストGoogleTestを再実行し、祝日抽出・判定・日数計算を全件通過させる
- [X] T026 [P] `specs/005-japan-holiday-display/quickstart.md`の実機確認手順を実施し、取得件数、祝日表示、再取得、温湿度継続を確認する

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**: 依存なし、直ちに開始可能
- **Foundational (Phase 2)**: Setup完了後、全ユーザーストーリーをブロック
- **User Story 1 (Phase 3)**: Foundational完了後に開始
- **Polish (Phase 4)**: US1完了後に開始

### Within Each User Story

- 純粋祝日ロジックのテストを実装前に追加し、失敗することを確認する
- 純粋祝日ロジックをHTTPS取得処理より先に完成させる
- HTTPS取得と証明書検証を画面統合より先に完成させる
- 祝日取得失敗時も既存時計・温湿度表示を維持する

### Parallel Opportunities

- T001～T006は異なるファイルで並列可能
- T012とT013は同じテストファイルを編集するため直列実施
- T026は実機確認として独立可能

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
T012: 次祝日までの日数境界テストをtests/test_holiday_logic.cppへ追加
T013: 年またぎの祝日検索テストをtests/test_holiday_logic.cppへ追加
```

同じファイルへの同時編集が競合するため、実際の作業では直列化するか、テストケースを明確に分けて調整する。

## Notes

- すべてのタスクはチェックボックス、順序番号、該当ラベル、ファイルパスを含む
- 日付抽出、祝日判定、次祝日計算は`holiday_logic.c`へ集約する
- HTTPS取得と証明書検証は`holidays_jp.c`へ分離する
