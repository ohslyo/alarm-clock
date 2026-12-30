# 実装計画: Grove OLED 「test」表示

**ブランチ**: `002-grove-oled-test` | **作成日**: 2026-12-30 | **仕様**: [spec.md](./spec.md)

## 概要

既存のPico 2 W CMakeプロジェクトを利用し、I2C0とPico SDKの`hardware_i2c`でGrove OLED
（SSD1315、128x64）を初期化する。専用の`oled.c`と`oled.h`にSSD1306互換コマンド、静的フレームバッファ、
フォントデータ、文字描画処理を実装し、起動時に「test」を表示する。

## 技術コンテキスト

**言語/バージョン**: C11

**主な依存関係**: Pico SDK 2.3.1、`pico_stdlib`、`hardware_i2c`

**ストレージ**: OLEDフレームバッファを静的確保する。動的確保は使用しない。

**テスト**: Raspberry Pi Pico VS Code拡張の「Compile Pico Project」、Pico 2 WとOLEDの実機確認。
実機依存のI2C/OLED表示はホスト側GoogleTest対象にしない。

**対象プラットフォーム**: Raspberry Pi Pico 2 W、Grove 0.96インチOLED（SSD1315、128x64）

**プロジェクト種別**: 組込みファームウェア、既存エントリーポイントとOLEDドライバ

**性能目標**: 電源投入後に「test」を明瞭に表示する

**制約**:
- I2C0を使用し、SDAはGP4、SCLはGP5、通信速度は400kHz
- I2Cアドレスは0x3C
- SSD1315はSSD1306互換コマンドで制御する
- 外部ライブラリを追加せず、Pico SDKの`hardware_i2c`のみ使用する
- 表示ドライバは`oled.c`と`oled.h`に分け、フォントデータもそこに含める
- フレームバッファは静的確保し、動的確保は使用しない
- `CMakeLists.txt`へのソース追加と`hardware_i2c`リンク追加のみ許可する
- オンボードLED点滅は停止してよい

**規模/範囲**: OLED初期化、フレームバッファ、文字描画、起動時の固定文字表示

## 準拠確認

*ゲート: フェーズ0の調査前に必ず合格し、フェーズ1の設計後に再確認する。*

- CとPico SDK: 合格 - C11と`hardware_i2c`を使用する。
- 小さく段階的な実装: 合格 - OLED表示の最小機能に限定する。
- ハードウェア確認段階: 合格 - 実機で「test」の表示を確認する。
- 警告なしビルドゲート: 合格 - Pico SDKビルドで警告を欠陥として扱う。
- 秘密情報: 合格 - 認証情報やネットワーク接続を使用しない。
- 外部ライブラリ追加なし: 合格 - Pico SDKのみを使用する。
- ホストテスト分離: 合格 - 実機依存表示はホストテスト対象にしない。

## プロジェクト構成

### この機能の文書

```text
specs/002-grove-oled-test/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
└── checklists/
    └── requirements.md
```

### リポジトリルートのソースコード

```text
CMakeLists.txt
alarm-clock.c
oled.c
oled.h
pico_sdk_import.cmake
```

**構成判断**: OLEDドライバを`oled.c`と`oled.h`に分離し、起動処理は既存の`alarm-clock.c`に保持する。
フレームバッファとフォントデータは`oled.c`内の静的データとして管理する。

## 複雑性の追跡

憲章違反がないため、正当化は不要である。
