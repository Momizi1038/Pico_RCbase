# Pico_RCbase

Raspberry Pi Pico 2 W向けのモーター制御・Bluepad32プロジェクトです。

## ビルド環境

- Raspberry Pi Pico SDK 2.2.0
- Pico SDKで利用するARM GNUツールチェーン
- CMakeとNinjaまたはMake
- Pico SDKの場所を示す`PICO_SDK_PATH`環境変数
- Ubuntu/WSL2ではpicotool用の`libusb-1.0-0` (`sudo apt install libusb-1.0-0`)

## ビルド

プロジェクトのルートディレクトリで次を実行します。

```sh
./build.sh
```

`build.sh`はCMakeを構成してからビルドします。作業ディレクトリに依存せず実行でき、生成物は`build/`に出力されます。Pico 2 W向けのUF2ファイルは`build/Motor_Control_test.uf2`です。ビルド後はWSL2からWindowsエクスプローラーで`build/`を開きます。
対話端末でビルドに失敗した場合はエラーを確認できるようEnter入力を待ちます。終了コードはそのまま保持します。

## クリーンビルド

```sh
./clean_build.sh
```

既存の`build/`を削除してから、構成とビルドをやり直します。
