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
3. `PATH` 内の絶対パスのディレクトリ

プロジェクト内のドライバーを使う場合は、`service.driver_executable` でそのファイルを指定してください。自動起動時は、リクエストの送信前に、接続したループバックソケットが起動済みの子プロセスに属することを確認します。Linuxでは procfs を通じて子プロセスのファイル記述子を参照できる必要があります。自動起動を無効にした場合は、呼び出し側が既存サービスを選択し、その接続先を信頼します。

HTTP診断ログにはメソッド、ステータス、バイト数を記録します。デバッグログやサービスログの出力先には、非公開ディレクトリ内にある実行アカウント所有の通常ファイルを指定してください。広いアクセス権の既存ログ、リンクを経由するパス、Windowsのネットワークパスやデバイスパスは拒否します。Windowsでは通常のローカルドライブのパスを使用してください。旧版のログの権限が広い場合は、新しいファイル名を指定すると移行できます。

1回の応答で受け取れる本文は64 MiBまでです。JSONの入れ子は64階層、値は応答全体で65,536個までです。配列とオブジェクト自体もそれぞれ1個と数えます。大きなスクリプト結果は複数回に分けて取得してください。

Windowsではドライバーに渡すハンドルを標準入出力に限定します。ドライバーの起動と並行して、組み込み先のアプリケーションが別の子プロセスを起動する場合、その起動処理にも明示的なハンドルリストを指定してください。全ハンドルの継承を許すと、起動時に一時使用する標準入出力がその子にも渡る可能性があります。

C++版のLinuxでの自動起動には、pidfdによる子プロセスの識別、シグナル送信、回収に対応したLinux 5.4以降が必要です。また、ドライバーのループバックポートには同じネットワーク内の別プロセスからも接続できます。信頼境界の異なる利用者がいる場合は、クライアントとドライバーを同じ専用の仮想マシンまたは隔離されたネットワーク名前空間で実行してください。

両言語とも、終了要求を始めたセッションでの通常操作を拒否します。通信障害で終了を確認できなかった場合は同じドライバーで `quit()` を再試行できます。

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
