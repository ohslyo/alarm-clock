# Wi-Fi/NTP 内部API契約

## Wi-Fi/NTP

- `wifi_ntp_init()`: cyw43_archとSNTPを初期化し、NTPサーバを設定する。
- `wifi_ntp_connect()`: 設定済みSSIDとパスワードで接続を開始し、接続結果を返す。
- `wifi_ntp_get_time()`: 取得済みのUTCマイクロ秒基準、受信時の単調時刻、
  同期世代を返す。
- `wifi_ntp_set_utc_microseconds()`: SNTPコールバックからUTCマイクロ秒と
  受信時の単調時刻を保存する。

## 純粋時刻関数

- `clock_time_from_utc(utc)`: UTCへ9時間を加算し、日本時間へ変換する。
- `clock_time_format_date(jst)`: `yyyy/mm/dd(week)`形式の日付文字列を生成する。
- `clock_time_format_time(jst)`: 24時間制の`hh:mm:ss`形式の時刻文字列を生成する。
- `clock_time_weekday(jst)`: `Mon`から`Sun`の英語3文字曜日を返す。

## 入出力不変条件

- 日本時間はUTCへ9時間加算して算出する。
- 日付・曜日変換は実機APIへ依存しない。
- 接続失敗時も温湿度表示用の独立更新を停止しない。
