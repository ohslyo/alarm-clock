# クイックスタート: Grove OLED 「test」表示

## 前提条件

- Raspberry Pi Pico 2 W
- Grove 0.96インチOLEDディスプレイ（SSD1315、128x64）
- SDAをGP4、SCLをGP5へ接続したI2C配線
- Pico SDKとRaspberry Pi Pico VS Code拡張

## ビルド

1. プロジェクトをVS Codeで開く。
2. Raspberry Pi Pico拡張の「Compile Pico Project」を実行する。
3. コンパイラとリンカの警告がないことを確認する。

## 実機確認

1. Pico 2 Wへ生成したファームウェアを書き込む。
2. Pico 2 WとOLEDを電源投入する。
3. OLED画面に「test」が表示されることを確認する。
4. 電源を再投入し、「test」が再表示されることを確認する。

## 合格基準

- OLED画面に「test」が明瞭に表示される
- GP4/SDA、GP5/SCLの構成で表示できる
- 電源再投入後も手動操作なしで「test」が表示される
- オンボードLED点滅は不要であり、表示確認を妨げない
