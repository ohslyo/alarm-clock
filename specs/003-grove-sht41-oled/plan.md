# Implementation Plan: Grove SHT41 温湿度 OLED 表示

**Branch**: `003-grove-sht41-oled` | **Date**: 2026-12-30 | **Spec**: [spec.md](./spec.md)

## Summary

SHT41の高精度測定コマンドを実行し、CRCを検証した後に温度・湿度へ変換してOLEDへ1秒ごとに表示する。起動直後はOLEDへ`starting`を表示し、センサ読取り失敗時はOLEDとUSBシリアルへ`sensor error`を出力して約1秒後に再試行する。センサとOLEDは専用モジュールで初期化したI2C0（SDA=GP4、SCL=GP5）を共有し、既存OLEDドライバを再利用する。変換とCRCを純粋関数として分離し、ホスト側GoogleTestで検証可能にする。

## Technical Context

**Language/Version**: C11（Pico SDK）、C++17（ホストテスト）

**Primary Dependencies**: Pico SDK、hardware_i2c、hardware_gpio、既存OLEDドライバ、GoogleTest 1.15.2

**Storage**: N/A

**Testing**: Pico実機確認、ホスト側GoogleTest、Pico SDK警告なしビルド

**Target Platform**: Raspberry Pi Pico 2 W

**Project Type**: 組込み単一実行ファイル

**Performance Goals**: 電源投入後5秒以内に初回表示、以後概ね1秒周期で更新

**Constraints**: I2C0共有、GP4/GP5のピン割り当てを専用モジュールへ集約、SHT41アドレス0x44、コマンド0xFD後10ms待機、取得データ6バイト、浮動小数点printfを表示整形に使用しない

**Scale/Scope**: 温度・湿度の取得、検証、変換、OLED表示、および純粋ロジックのホストテスト

## Constitution Check

*GATE: Phase 0前に適合必須。Phase 1設計後に再確認。*

- I. C11/Pico SDKを使用し、既存OLEDドライバを再利用する: 適合
- II. センサドライバ、純粋ロジック、表示統合を小さく分離する: 適合
- III. 実機で電源投入、初回表示、1秒更新、単位表示を確認する計画を含む: 適合
- IV. Picoビルドを警告なしで実行する計画を含む: 適合
- V. 秘密情報は追加しない: 適合
- VI. 仕様・計画・タスク・テスト・報告を日本語で記述する: 適合
- VII. CRCと変換を純粋関数として分離し、testsでGoogleTestを使用する: 適合
- VIII. ソース・テストコメントは日本語で理由を説明し、公開関数ヘッダへ用途・引数・戻り値を記述する: 適合
- IX. I2C0とGPIOは専用モジュールで初期化し、機器ドライバへ初期化済みI2Cを注入する: 適合

## Project Structure

### Documentation (this feature)

```text
specs/003-grove-sht41-oled/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   └── sht41-api.md
└── tasks.md
```

### Source Code (repository root)

```text
sht41_math.c        # Pico SDK非依存のCRC・変換純粋関数
sht41_math.h
sht41.c             # SHT41 I2C送受信と実機依存処理
sht41.h
hardware_init.c     # 共有I2C0とGPIOの初期化
hardware_init.h
oled.c
oled.h
alarm-clock.c       # main側で初期化順序と状態遷移を明示
tests/
├── CMakeLists.txt
└── test_sht41.cpp   # ホスト側CRC・変換テスト
```

**Structure Decision**: 既存の単一実行ファイル構成を維持し、Pico SDK非依存の純粋関数は`sht41_math.c`/`sht41_math.h`へ分離する。I2C送受信は`sht41.c`/`sht41.h`へ分離する。共有I2C0とGPIOは`hardware_init.c`/`hardware_init.h`へ集約し、OLEDとSHT41には初期化済みI2Cを注入する。ホストテストは既存の独立`tests/`プロジェクトへ追加する。

## Complexity Tracking

該当なし
