# ビルドガイド

このリポジトリでは、Pico SDK向けファームウェアとホスト側テストを別々にビルドする。
ビルド手順は憲章ではなく、この運用ガイドへ記録する。

## Pico SDK付属ツールをPATHへ追加する

現在の環境では、CMakeとNinjaは通常のPATHにないため、次のコマンドで一時的に追加する。

```sh
export PATH="$HOME/.pico-sdk/cmake/v4.3.4/bin:$HOME/.pico-sdk/ninja/v1.13.2:$PATH"
```

確認は次のコマンドで行う。

```sh
cmake --version
ninja --version
```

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
cmake -S tests -B tests/build
cmake --build tests/build --parallel
ctest --test-dir tests/build --output-on-failure
```

ホスト側テストはPico向けビルドとは分離して実行する。テスト対象と追加方法は
`tests/CMakeLists.txt`を基準にする。
