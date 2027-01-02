# Implementation Plan: 日本の祝日表示

**Branch**: `005-japan-holiday-display` | **Date**: 2026-12-31 | **Spec**: [spec.md](./spec.md)

## Summary

NTPで日本時間を取得した後、Pico SDKの`pico_lwip_mbedtls`と`pico_mbedtls`を使い、`holidays-jp.github.io`へHTTPSで今年と来年の祝日JSONを取得する。ルートCA証明書を埋め込み、接続先ホスト名をSNIへ渡して証明書を検証する。JSONは外部ライブラリを使わず、日付文字列の抽出、祝日判定、次の祝日までの日数計算をPico SDK非依存の`holiday_logic.c`へ分離する。既存の時計、温湿度、Wi-Fiモジュールへ互換性を保ちながら統合する。

## Technical Context

**Language/Version**: C11（Pico SDK）、C++17（ホストテスト）

**Primary Dependencies**: Pico SDK、cyw43_arch、Background lwIP、ALTCP、Mbed TLS、pico_lwip_mbedtls、pico_mbedtls、既存clock_time/OLED/SHT41、GoogleTest 1.15.2

**Storage**: 埋め込みルートCA証明書、祝日データのRAM保持、前回取得成功データ

**Testing**: ホスト側GoogleTest、Pico実機確認、Pico SDK警告なしビルド

**Target Platform**: Raspberry Pi Pico 2 W

**Project Type**: 組込み単一実行ファイル

**Performance Goals**: NTP時刻取得後に祝日データ取得を開始し、時計・温湿度表示を継続する

**Constraints**: 取得先はholidays-jp API、当年と翌年を取得、起動時と24時間ごとに再取得、取得失敗時は5分ごとに再試行、TLS証明書検証必須、SNIでホスト名指定、外部JSONライブラリ不使用、取得失敗時は前回データ継続

**Scale/Scope**: HTTPS通信、証明書検証、最小JSON抽出、祝日判定、次祝日計算、OLED統合、シリアルログ、ホストテスト

## Constitution Check

- I. C11/Pico SDKを使用する: 適合
- II. HTTPS取得、最小JSON抽出、祝日判定を小さなモジュールへ分離する: 適合
- III. 実機で取得成功、取得失敗時の継続表示、再取得周期を確認する計画を含む: 適合
- IV. Picoビルドを警告なしで実行する計画を含む: 適合
- V. ネットワーク秘密情報を追加せず、証明書を公開データとして埋め込む: 適合
- VI. 文書とコメントは日本語または英語で理由を説明する: 適合
- VII. 日付抽出と次祝日計算をPico SDK非依存関数へ分離しGoogleTestで検証する: 適合
- VIII. 公開関数へヘッダ側説明を付ける: 適合
- IX. 共有I2C初期化を変更せず、既存の初期化済みI2Cを引き続き利用する: 適合

## Project Structure

### Documentation (this feature)

```text
specs/005-japan-holiday-display/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
└── tasks.md
```

### Source Code (repository root)

```text
mbedtls_config.h
holidays_jp.c       # HTTPS取得と祝日API応答の受信
holidays_jp.h
holiday_logic.c     # Pico SDK非依存の日付抽出・祝日判定・次祝日計算
holiday_logic.h
root_ca.h           # 埋め込みルートCA証明書
alarm-clock.c       # 既存時計・温湿度表示へ祝日表示を統合
tests/
└── test_holiday_logic.cpp
```

**Structure Decision**: 既存の時計、温湿度、Wi-Fiモジュールの責務を維持する。HTTPS取得と証明書検証は`holidays_jp.c`へ分離し、取得したAPI応答を`holiday_logic.c`へ渡す。日付文字列の抽出、祝日判定、次祝日計算はPico SDK非依存の`holiday_logic.c`へ集約する。TLS設定は新しい`mbedtls_config.h`と既存`lwipopts.h`へ追加し、ルートCAは専用ヘッダへ埋め込む。

## Complexity Tracking

該当なし
