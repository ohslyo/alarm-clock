# 検証ガイド: Wi-Fi NTP 時計表示

## 前提

- Raspberry Pi Pico 2 W
- OLED、SHT41
- Wi-Fiアクセスポイント
- `wifi_config.h`へ実運用SSIDとパスワードを設定済み

## ホスト側テスト

```sh
cmake -S tests -B tests/build
cmake --build tests/build
ctest --test-dir tests/build --output-on-failure
```

確認項目:

- UTC境界をまたぐ日本時間変換
- 閏年を含む日付変換
- 曜日を含む`yyyy/mm/dd(week)`形式
- 24時間制の`hh:mm:ss`形式

## 実機確認

1. 電源を投入し、OLEDへ接続中表示が出ることを確認する。
2. Wi-Fi接続後、30秒以内に日本時間の日付・曜日と時刻へ切り替わることを確認する。
3. 時刻が概ね1秒ごとに更新されることを確認する。
4. 温湿度が時刻表示と同じ画面へ継続表示されることを確認する。
5. 接続不可環境で接続失敗表示と再試行を確認し、温湿度表示が止まらないことを確認する。
6. リポジトリ検索で実運用SSIDとパスワードが検出されないことを確認する。
