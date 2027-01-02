# alarm-clock

Raspberry Pi Pico 2 WHで作る卓上時計。組み込み学習とAI支援による開発の練習用の個人的なプロジェクト。

## できること

- Wi-Fi経由でNTP時刻を同期し、日付と時刻を表示する
- SHT41で温度・湿度を表示する
- holidays-jp APIから祝日を取得し、次の祝日までの日数を表示する

## ハードウェア

- Raspberry Pi Pico 2 WH
- Grove OLED 0.96インチ（SSD1315、I2C0 GP4/GP5）
- Grove温湿度センサ SHT41（I2C0共有）

## ビルド

[BUILDING.md](BUILDING.md) を参照してください。

```sh
cp wifi_config.h.example wifi_config.h
```

実運用用の`wifi_config.h`にはSSIDとパスワードを記載しますが、リポジトリへコミットしません。
