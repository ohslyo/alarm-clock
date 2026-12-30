# 実装計画: Pico 2 W オンボードLED点滅

**ブランチ**: `001-pico2w-led-blink` | **作成日**: 2026-12-30 | **仕様**: [spec.md](./spec.md)

## 概要

既存の `alarm-clock.c` エントリーポイント内に、Raspberry Pi Pico 2 Wの電源投入時オンボードLED点滅を
最小構成で実装する。CYW43ドライバを初期化し、`sleep_ms`を使ってCYW43の無線チップ側LED GPIOを
0.5秒間隔で交互に切り替える。Wi-Fi接続、追加モジュール、追加ライブラリは使用しない。

## 技術コンテキスト

**言語/バージョン**: C11

**主な依存関係**: Pico SDK 2.3.1、`pico_stdlib`、`pico/cyw43_arch`

**ストレージ**: N/A

**テスト**: Raspberry Pi Pico VS Code拡張の「Compile Pico Project」、Pico 2 Wの実機LED観察。
ホスト側テストの土台を `tests/` に作り、GoogleTestをCMakeの`FetchContent`で取得する。Pico向けの
ビルドからテストは除外する。今回のLED点滅そのものは実機依存のため、ホストテスト対象にせず実機で確認する。

**対象プラットフォーム**: Raspberry Pi Pico 2 W

**プロジェクト種別**: 組込みファームウェア、既存エントリーポイント1個

**性能目標**: 点灯0.5秒、消灯0.5秒を目視できること

**制約**: 既存のCMakeプロジェクトを使用すること。Wi-Fiネットワーク接続を行わないこと。
モジュールやライブラリを追加しないこと。通常のRP2350 GPIOではなくCYW43 LED制御を使用すること。

**規模/範囲**: ファームウェアループ1個とハードウェア検証段階1個

## 準拠確認

*ゲート: フェーズ0の調査前に必ず合格し、フェーズ1の設計後に再確認する。*

- CとPico SDK: 合格 - C11と既存のPico SDK APIを使用する。
- 小さく段階的な実装: 合格 - エントリーポイント内の1動作に限定する。
- ハードウェア確認段階: 合格 - quickstartでは実機LEDの観察を要求する。
- 警告なしビルドゲート: 合格 - Pico SDKビルドで警告を欠陥として扱う。
- 秘密情報: 合格 - 認証情報やネットワーク接続を導入しない。
- モジュール/ライブラリ追加なし: 合格 - 既存プロジェクト構成と依存関係を維持する。

## プロジェクト構成

### この機能の文書

```text
specs/001-pico2w-led-blink/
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
pico_sdk_import.cmake
```

**構成判断**: 既存の単一実行ファイルプロジェクトを維持し、変更対象を `alarm-clock.c` に限定する。
機能契約やデータ永続化は必要ない。

## 複雑性の追跡

憲章違反がないため、正当化は不要である。
