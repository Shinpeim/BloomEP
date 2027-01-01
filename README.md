# Bloom EP

Bloom EPは、音ごとにトレモロ、コーラス、パンを独立してコントロールできるRhodes系のエレピ音源です。AUとVST3に対応しています。

## インストール

macOS 12以降（Apple Silicon / Intel）に対応しています。Logic ProではAUを使います。

[最新版のZIPをダウンロード](https://github.com/Shinpeim/BloomEP/releases/latest/download/BloomEP-macOS.zip)して展開し、同梱の[README.txt](packaging/README.txt)に従ってインストールしてください。Apple未公証のため、警告が出た場合の手順も同梱しています。

## 使い方

モジュレーションマトリクスで Source に `ENV 1`、Destination に `Trem Depth` を選び、Amount をプラスにします。ENV 1 の Attack を長めに設定してください。

和音を押さえたまま、高音で短いメロディを弾いてみてください。伸ばした和音には徐々にトレモロがかかり、メロディは一音ずつまっすぐに立ち上がります。

## 開発

MacでのビルドにはXcode Command Line Tools、Git、CMakeが必要です。初回ビルド時にJUCEをダウンロードします。

| コマンド | 用途 |
| --- | --- |
| `make au` / `make vst3` | 各形式のプラグインをビルド |
| `make test` | DSPテストを実行 |
| `make demo` | 試聴用WAVを生成（FFmpegが必要） |
| `make doctor` | 開発環境とGitHub CLIの認証状態を確認 |

## ライセンス

Bloom EPのコードは[MIT License](LICENSE)です。[JUCE](https://github.com/juce-framework/JUCE)には独自のライセンスが適用されます。
