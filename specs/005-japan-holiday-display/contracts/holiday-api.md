# 祝日表示 内部API契約

## HTTPS取得

- `holidays_jp_fetch(year)`: 指定年の祝日APIへTLS接続し、年次JSONを取得する。
- `holidays_jp_refresh(current_year)`: 当年と翌年を取得し、成功範囲を祝日データへ反映する。

## 純粋関数

- `holiday_extract_dates(json, length, output)`: JSONから日付文字列を抽出する。
- `holiday_is_today(dates, count, today)`: 指定日が祝日か判定する。
- `holiday_days_until_next(dates, count, today)`: 今日より後の次の祝日までの日数を返す。

## 入出力不変条件

- 当年と翌年の祝日データを別々に取得する。
- JSON解析は日付文字列の抽出に限定する。
- 取得失敗時は前回の祝日データを上書きしない。
- 祝日判定が利用できない場合でも時計・温湿度表示は継続する。
- 正常取得後は24時間ごと、取得失敗時は5分ごとに再試行する。
