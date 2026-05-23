# C++ / Rust 向け WebDriver クライアント

言語: [العربية](README.ar.md) | [中文](README.zh.md) | [English](README.md) | [Français](README.fr.md) | [Русский](README.ru.md) | [Español](README.es.md) | 日本語

このディレクトリには、C++ と Rust から利用できる小さな WebDriver クライアントを収録しています。

どちらも W3C WebDriver HTTP API を直接呼び出し、WebDriver 実行ファイルの自動起動に対応しています。既定ブラウザーは Firefox ですが、Chrome と Edge も API 上で利用できます。

## 構成

- `cpp/`: C++23 向け WebDriver ライブラリ
- `rust/`: Rust 2024 edition 向け WebDriver ライブラリ

## 主な機能

- `geckodriver`、`chromedriver`、`msedgedriver` の自動起動
- Firefox、Chrome、Edge に対応
- 要素検索、テキスト取得、属性取得、クリック、クリア、キー入力、暗黙待機、JavaScript実行
- Windows と Linux に対応
- HTTPレスポンスのサイズ上限と境界チェック
- WebDriverサービスログとHTTP通信ログ

## WebDriver実行ファイルの探索順

1. 設定で明示したパス
2. 環境変数
   - Firefox: `GECKODRIVER`、`WEBDRIVER_FIREFOX_DRIVER`
   - Chrome: `CHROMEDRIVER`、`WEBDRIVER_CHROME_DRIVER`
   - Edge: `MSEDGEDRIVER`、`WEBDRIVER_EDGE_DRIVER`
3. カレントディレクトリ
4. `./drivers`
5. `PATH`

Windowsでは `.exe` 付き、Linuxでは拡張子なしの実行ファイル名を使います。

## ビルド

C++:

```powershell
cd cpp
cmake -S . -B build -A x64
cmake --build build --config Release
```

Rust:

```powershell
cd rust
cargo build --release --examples
```

詳細は各サブディレクトリのREADMEを参照してください。

- [C++ README](cpp/README.ja.md)
- [Rust README](rust/README.ja.md)
