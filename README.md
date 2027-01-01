# Bloom EP

Bloom EPは、音ごとにトレモロ、コーラス、パンを独立してコントロールできるRhodes系のエレピ音源です。AUとVST3に対応しています。

## インストール

macOS 12以降（Apple Silicon / Intel）に対応しています。Logic ProではAUを使います。

[最新版のZIPをダウンロード](https://github.com/Shinpeim/BloomEP/releases/latest/download/BloomEP-macOS.zip)して展開し、同梱の[README.txt](packaging/README.txt)に従ってインストールしてください。Apple未公証のため、警告が出た場合の手順も同梱しています。

## 使い方

画面上部のプリセットメニューで「Surge Rich」を選び、和音を押さえたまま高音で短いメロディを弾いてみてください。伸ばした和音には徐々にトレモロがかかり、メロディは一音ずつまっすぐに立ち上がります。

どのプリセットを選んでも、AMPとOutputを含む全パラメータがその音色の設定に切り替わります。

「Original」を選ぶと、AMPとOutputを含む全パラメータが起動時の値に戻ります（Mix 0%、Output −6 dB）。

Tone画面のAMPでMixを上げると、DI音にアンプ音が加わります。初期値は0%です。Driveで歪み、Trebleで高域を調整できます。Speakerはアンプのライン音（0%）と内蔵キャビネットIRを通した音（100%）のバランスです。「Surge Rich」はMix 0%、Output −6 dBです。

旧バージョンで外部IRを保存したプロジェクトも内蔵IRで再生されます。再保存すると外部IRは引き継がれません。

「Velvet」では、各音のコーラスが0.75 Hzで揺れ、打鍵から0.65秒で40%まで深くなります。「Crystal」では、音域に応じて定位が左右に広がり、各音のトレモロが1.2秒かけて6.4 Hzから1.6 Hzまで減速します。「Pillow」では、弱く弾いた音ほどゆっくりしたトレモロが深くかかり、ベロシティ99以上では揺れません。「Ice Bell」では、各音が異なる位相で左右に動き、打鍵から0.38秒でパンの変調量が80%に達します。強く弾くほどコーラスのミックス量が増え、最大55%になります。「Reverse Pickup」では、音ごとに速さの異なる緩やかな音程の揺れに、6.2 Hzの細かな揺れを重ねています。音量は同じ試聴フレーズのラウドネスを基準に調整しています。

ダンパーペダルを踏むと（CC64の値が64以上）、演奏に応じて共鳴が加わり、鍵盤から指を離しても音が自然に減衰しながら続きます。ペダルを離すと共鳴が薄れ、指を離した音だけがリリースに移ります。押さえている音はそのまま続きます。Damperで離鍵音の大きさを調整できます。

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
