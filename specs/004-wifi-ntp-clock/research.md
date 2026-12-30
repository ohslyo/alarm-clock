# 調査結果: Wi-Fi NTP 時計表示

## 決定 1: Wi-Fi接続

- **Decision**: Pico SDKの`cyw43_arch`をBackground lwIPモードで使用する。
- **Rationale**: Pico 2 WのWi-FiスタックをPico SDKの標準構成で利用し、メインループとネットワーク処理を分離できる。
- **Alternatives considered**: Pollモードはメインループから明示的なポーリングを必要とするため、温湿度と表示更新を並行維持しにくい。

## 決定 2: 時刻取得

- **Decision**: lwIP SNTPを使用し、サーバを`ntp.nict.jp`へ設定する。
- **Rationale**: ユーザー指定のNTPサーバでUTCを取得でき、Pico SDKのネットワーク構成へ統合しやすい。
- **Alternatives considered**: 独自UDP/NTP実装は再実装範囲が増えるため採用しない。

## 決定 3: 日本時間

- **Decision**: SNTPで得たUTCへ9時間を加算し、日本時間へ変換する。
- **Rationale**: 指定要件に一致し、日本標準時は夏時間を使用しない。
- **Alternatives considered**: タイムゾーンライブラリは依存追加を伴うため採用しない。

## 決定 4: 日付・曜日変換

- **Decision**: UTCからの日本時間変換後の年月日・曜日計算を純粋関数へ分離する。
- **Rationale**: 実機なしで境界日・閏年・曜日をGoogleTestで検証できる。
- **Alternatives considered**: main内の実機依存処理に埋め込む方法はホストテストを困難にするため採用しない。

## 決定 5: 秘密設定

- **Decision**: 実運用SSIDとパスワードを`wifi_config.h`へ定義し、`.gitignore`で除外する。`wifi_config.h.example`にはプレースホルダーのみを置く。
- **Rationale**: ユーザー指定の設定方式で秘密情報をリポジトリへ含めない。
- **Alternatives considered**: ソースへ直接埋め込む方法は秘密情報漏えいリスクがあるため採用しない。
