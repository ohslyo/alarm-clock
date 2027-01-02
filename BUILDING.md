# ビルドガイド

このリポジトリでは、Pico SDK向けファームウェアとホスト側テストを別々にビルドする。
ビルド手順は憲章ではなく、この運用ガイドへ記録する。

## Pico SDKとツールチェーンを設定する

現在の環境では、Pico SDK、ツールチェーン、CMake、Ninjaは通常のPATHにないため、
VS Codeの外のターミナルやシェルからビルドする場合は、次の環境変数を設定する。

```sh
export PICO_SDK_PATH="$HOME/.pico-sdk/sdk/2.3.1"
export PICO_TOOLCHAIN_PATH="$HOME/.pico-sdk/toolchain/15_2_Rel1"
export PATH="$HOME/.pico-sdk/toolchain/15_2_Rel1/bin:$HOME/.pico-sdk/picotool/2.3.1/picotool:$HOME/.pico-sdk/cmake/v4.3.4/bin:$HOME/.pico-sdk/ninja/v1.13.2:$PATH"
```

確認は次のコマンドで行う。

```sh
cmake --version
ninja --version
arm-none-eabi-gcc --version
```

## Wi-Fi設定ファイルを用意する

新しくcloneした直後は、実運用用の`wifi_config.h`が存在しない。リポジトリの雛形を
コピーしてから、ローカルのSSIDとパスワードを設定する。

```sh
cp wifi_config.h.example wifi_config.h
```

`wifi_config.h`はローカル設定ファイルであり、コミットしない。

## ファームウェアをビルドする

リポジトリルートから実行する。

```sh
cmake -S . -B build -G Ninja
cmake --build build --parallel
```

初回構成または既存の`build/`を再構成する場合も上記を実行する。生成物は
`build/alarm-clock.uf2`などの`build/`配下に出力される。

## ホスト側テストをビルドして実行する

リポジトリルートから実行する。

```sh
cmake -S tests -B tests/build -G Ninja
cmake --build tests/build --parallel
ctest --test-dir tests/build --output-on-failure
```

ホスト側テストはPico向けビルドとは分離して実行する。テスト対象と追加方法は
`tests/CMakeLists.txt`を基準にする。初回構成時はGoogleTestをネットワーク経由で
取得するため、GoogleTestの取得に必要なネットワーク接続が必要になる。
