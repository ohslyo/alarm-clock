# Tasks: Grove SHT41 温湿度 OLED 表示

**Input**: Design documents from `/specs/003-grove-sht41-oled/`

**Prerequisites**: plan.md、spec.md、research.md、data-model.md、contracts/

**Tests**: ユーザー指定に従い、CRCと変換のホスト側GoogleTestを含める。

**Organization**: 単一のP1ユーザーストーリーを独立した実装単位として構成する。

## Format: `[ID] [P?] [Story] Description`

- **[P]**: 異なるファイルであり、未完了タスクへの依存がない並列可能タスク
- **[Story]**: このタスクが属するユーザーストーリー（US1）
- 説明には実行対象のファイルパスを含める

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: 実装に必要な共通ファイルとビルド接続を準備する

- [x] T001 [P] SHT41純粋関数の公開APIを`sht41_math.h`に定義する
- [x] T002 [P] SHT41実機I2C APIを`sht41.h`に定義する
- [x] T003 [P] ホストテストのソース登録を`tests/CMakeLists.txt`へ追加する

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: 全ユーザーストーリーが利用するCRC・変換ロジックを実装する

**⚠️ CRITICAL**: このフェーズ完了前にユーザーストーリー実装へ進めない

- [x] T004 `sht41_math.c`に多項式0x31、初期値0xFFのCRC-8計算を実装する
- [x] T005 `sht41_math.c`に温度・湿度の指定変換式と湿度0～100丸めを実装する
- [x] T006 `tests/test_sht41.cpp`にCRC既知ベクトル、正常/不正CRC、境界値変換、湿度範囲のGoogleTestを追加する
- [x] T007 ホストテストを実行し、`sht41_math.c`がPico SDKなしでビルド・通過することを確認する

**Checkpoint**: ホストから利用できる純粋関数とテスト基盤が準備完了

---

## Phase 3: User Story 1 - 電源投入後の温湿度表示 (Priority: P1) 🎯 MVP

**Goal**: 電源投入後にSHT41から検証済み温湿度を取得し、OLEDへ単位付きで1秒ごと表示する

**Independent Test**: 装置へ電源を供給し、OLEDへ温度と湿度が表示され、60秒間概ね1秒ごとに更新され続けることを実機確認する

### Tests for User Story 1

- [x] T008 [US1] `tests/test_sht41.cpp`へ温度・湿度生値のCRC検証失敗時に測定を使用しないケースを追加する
- [x] T009 [US1] `tests/test_sht41.cpp`へ温度・湿度の境界値と表示範囲に関するケースを追加する

### Implementation for User Story 1

- [x] T010 [US1] `sht41.c`にI2Cアドレス0x44、コマンド0xFD、10ms待機、6バイト読出しを実装する
- [x] T011 [US1] `sht41.c`で温度・湿度各データのCRCを検証し、検証済みのみ返す処理を実装する（data-model.mdの「温湿度測定値.温度」「温湿度測定値.湿度」）
- [x] T012 [US1] `CMakeLists.txt`へ`sht41.c`と`sht41_math.c`をPico実行ファイルに登録する
- [x] T013 [US1] `alarm-clock.c`へ初期化済みI2CをOLEDとSHT41へ渡し、約1秒周期の測定・表示更新を統合する
- [x] T014 [US1] `alarm-clock.c`で温度を小数第1位の数値と`C`、湿度を整数の数値と`%`へ`snprintf`で整形する（浮動小数点printfを使用しない）
- [x] T015 [US1] `alarm-clock.c`で測定失敗時に不正値を表示せず、次回成功時まで更新を停止する処理を追加する（data-model.mdの「OLED表示.状態」）
- [x] T019 [US1] `hardware_init.c`へI2C0とGP4/GP5の共有初期化を集約し、`alarm-clock.c`で初期化順序を明示する
- [x] T020 [US1] `alarm-clock.c`へ起動時の`starting`、センサ失敗時の`sensor error`、約1秒再試行、成功時の温湿度表示切り替えを追加する
- [x] T021 [US1] `alarm-clock.c`へUSBシリアルの起動・エラー・成功状態出力を追加する

**Checkpoint**: US1が単独で実機検証可能

---

## Phase 4: Polish & Cross-Cutting Concerns

**Purpose**: 完成度と実機確認を最終確認する

- [x] T016 Pico向けビルドを警告なしで実行し、`alarm-clock`成果物を生成する
- [x] T017 ホストGoogleTestを再実行し、CRC・変換テストを全件通過させる
- [x] T018 [P] `specs/003-grove-sht41-oled/quickstart.md`の実機確認手順に従い、電源投入、単位表示、約1秒更新、60秒継続を確認する

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**: 依存なし、直ちに開始可能
- **Foundational (Phase 2)**: Setup完了後、全ユーザーストーリーをブロック
- **User Story 1 (Phase 3)**: Foundational完了後に開始
- **Polish (Phase 4)**: US1完了後に開始

### Within Each User Story

- テストを実装前に追加し、失敗することを確認する
- 純粋関数を実機I2C処理より先に完成させる
- 測定処理をOLED表示統合より先に完成させる
- 実機確認はPicoビルド成功後に実施する

### Parallel Opportunities

- T002とT003は異なるファイルで並列可能
- US1のテストT008とT009は同じテストファイルを編集するため直列実施
- T018は実機確認を分担できる場合に並列可能

---

## Implementation Strategy

### MVP First (User Story 1 Only)

1. Phase 1 Setupを完了
2. Phase 2 Foundationalを完了
3. Phase 3 User Story 1を完了
4. 実機確認とホストテストを実施
5. MVPを検証して完了判定

### Parallel Example: User Story 1

```text
T008: CRC検証失敗ケースをtests/test_sht41.cppへ追加
T009: 境界値・表示範囲ケースをtests/test_sht41.cppへ追加
```

同じファイルへの同時編集が競合するため、実際の作業では直列化するか、テストケースを明確に分けて調整する。

## Notes

- すべてのタスクはチェックボックス、順序番号、該当ラベル、ファイルパスを含む
- 純粋関数は`sht41_math.c`/`sht41_math.h`へ分離し、Pico SDKへ依存させない
- 実機依存処理は`sht41.c`へ分離する

