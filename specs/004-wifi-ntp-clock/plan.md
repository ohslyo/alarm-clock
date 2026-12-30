# Implementation Plan: Wi-Fi NTP 時計表示

**Branch**: `004-wifi-ntp-clock` | **Date**: 2026-12-30 | **Spec**: [spec.md](./spec.md)

## Summary

Pico SDKの`cyw43_arch`（Background lwIP）でWi-Fiへ接続し、lwIPのSNTPで`ntp.nict.jp`からUTCを取得する。取得したUTCへ9時間を加えて日本時間へ変換し、OLEDへ日付・曜日と24時間制時刻を1秒ごと表示する。温湿度表示はWi-Fi接続状態に依存せず継続する。SSIDとパスワードは除外設定ファイルから読み込み、秘密情報をリポジトリへ含めない。

## Technical Context

**Language/Version**: C11（Pico SDK）、C++17（ホストテスト）

**Primary Dependencies**: Pico SDK、cyw43_arch、Background lwIP、lwIP SNTP、既存OLED/SHT41ドライバ、GoogleTest 1.15.2

**Storage**: `wifi_config.h`（除外）、`wifi_config.h.example`（雛形）

**Testing**: ホスト側GoogleTest、Pico実機確認、Pico SDK警告なしビルド

**Target Platform**: Raspberry Pi Pico 2 W

**Project Type**: 組込み単一実行ファイル

**Performance Goals**: 電源投入後30秒以内に時刻表示へ切り替え、時刻表示更新は概ね1秒周期

**Constraints**: 接続失敗時も温湿度表示を継続、NTPサーバはntp.nict.jp、UTCへ9時間加算、日付・曜日変換はPico SDK非依存純粋関数、秘密情報をリポジトリへ含めない

**Scale/Scope**: Wi-Fi接続、NTP時刻取得、日本時間変換、日付・曜日変換、OLED統合、設定ファイル管理、ホストテスト

## Constitution Check

- I. C11/Pico SDKを使用する: 適合
- II. 接続、時刻取得、変換、表示を小さな実装単位へ分離する: 適合
- III. 実機で接続中、接続失敗、時刻表示、温湿度継続を確認する計画を含む: 適合
- IV. Picoビルドを警告なしで実行する計画を含む: 適合
- V. Wi-Fi秘密情報を除外設定へ分離し、雛形のみをリポジトリへ含める: 適合
- VI. 文書とコメントは日本語または英語で理由を説明する: 適合
- VII. 日付・曜日変換など実機非依存ロジックをホストGoogleTestで検証する: 適合
- VIII. 公開関数へヘッダ側説明を付ける: 適合
- IX. 共有I2C初期化は専用モジュールへ集約し、機器ドライバへ初期化済みI2Cを渡す: 適合

## Project Structure

### Documentation (this feature)

```text
specs/004-wifi-ntp-clock/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
└── tasks.md
```

### Source Code (repository root)

```text
clock_time.c        # UTCから日本時間への変換と日付・曜日純粋関数
clock_time.h
wifi_ntp.c          # cyw43_archとSNTPを使う実機依存処理
wifi_ntp.h
wifi_config.h.example
alarm-clock.c       # 接続状態、時刻、温湿度の統合表示
tests/
└── test_clock_time.cpp
```

**Structure Decision**: 既存の単一実行ファイル構成を維持する。実機依存のWi-Fi/SNTP処理は`wifi_ntp.c`へ分離し、日付・曜日変換など実機非依存処理は`clock_time.c`へ分離する。`wifi_config.h`は実運用秘密情報を保持するため除外し、雛形だけをコミットする。

## Complexity Tracking

該当なし
