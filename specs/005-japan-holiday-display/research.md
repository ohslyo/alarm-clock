# 調査結果: 日本の祝日表示

## 決定 1: HTTPS通信

- **Decision**: Pico SDKの`pico_lwip_mbedtls`と`pico_mbedtls`を使用し、lwIPのALTCP上でTLSを構成する。
- **Rationale**: Pico SDK標準構成で証明書検証とSNIを扱えるため、既存Wi-Fiスタックへ統合しやすい。
- **Alternatives considered**: 独自TLS実装は脆弱性と実装量が増えるため採用しない。

## 決定 2: 証明書検証

- **Decision**: root CA証明書を埋め込み、サーバ証明書チェーンと接続先ホスト名を検証する。SNIには`holidays-jp.github.io`を渡す。
- **Rationale**: 接続先を暗号的に確認し、中間者による祝日データ置換を防ぐ。
- **Alternatives considered**: 証明書検証なしは利用者の表示を不正確にする可能性があるため採用しない。

## 決定 3: JSON解析

- **Decision**: 外部ライブラリを使わず、年月日が含まれる文字列を最小限抽出する。
- **Rationale**: API応答の用途は祝日の日付判定に限定され、組込みメモリを抑えられる。
- **Alternatives considered**: 汎用JSONライブラリは依存とRAM利用を増やすため採用しない。

## 決定 4: 純粋関数

- **Decision**: 日付文字列の抽出、祝日判定、次の祝日までの日数計算をPico SDK非依存の純粋関数へ分離する。
- **Rationale**: ホスト環境で境界日、年またぎ、祝日取得失敗時の判定をGoogleTestで検証できる。
- **Alternatives considered**: HTTPS処理内へ埋め込む方法は実機依存テストを増やすため採用しない。

## 決定 5: 前回データ継続

- **Decision**: 取得失敗時は直前に成功した祝日データを保持し、時計・温湿度表示と併用し続ける。
- **Rationale**: ネットワーク一時障害でも利用者が現在の祝日判定を失わない。
- **Alternatives considered**: 失敗時に祝日表示を消す方法は、既存時計・温湿度表示との一貫性を損ねるため採用しない。

## 決定 6: 再取得間隔

- **Decision**: 正常取得後は24時間ごとに再取得し、取得失敗時は5分ごとに再試行する。
- **Rationale**: 通常運用の通信頻度を抑えつつ、起動直後の一時障害で祝日判定が丸1日不明になる事態を避ける。
- **Alternatives considered**: 失敗時も24時間待つ方法は、起動直後の障害からの回復が遅すぎるため採用しない。
