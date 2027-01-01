# Bloom EP

Rhodes系エレピの各音に独立した揺れを付けられる、AU / VST3 音源の試作です。先に伸ばした和音を揺らしながら、新しく弾いた音は中央からまっすぐ立ち上げられます。

## プリセット

画面上部のプリセットメニューで「Surge Rich」を選び、和音を伸ばしながら短いメロディを弾いてみてください。各音のトレモロは1.3秒で深さ80%に達し、2.8秒かけて6.2 Hzから1.08 Hzまで減速します。左右の位相差は90°です。

「Original」で音色と変調を初期値に戻せます。どちらを選んでも出力レベルとアンプ・IRの設定は維持されます。

メニューで選んだプリセット名はプロジェクトに保存されます。選択後に音色を編集すると名前に「*」が付きます。プリセット名が未保存の場合は設定が一致する音色名を表示し、一致しなければ「Custom」と表示します。

## Macにインストールする

[最新版のBloomEP-macOS.zip](https://github.com/Shinpeim/BloomEP/releases/latest/download/BloomEP-macOS.zip) を展開し、DAWを終了して必要な形式をコピーしてください。macOS 12以降のApple Silicon / Intel対応です。

| 形式 | ファイル | コピー先（Finderで ⇧⌘G） |
| --- | --- | --- |
| AU（Logic Pro） | `Bloom EP.component` | `~/Library/Audio/Plug-Ins/Components/` |
| VST3 | `Bloom EP.vst3` | `~/Library/Audio/Plug-Ins/VST3/` |

アドホック署名のみでApple未公証のため、読み込み時に警告が出る場合があります。許可手順と再スキャン方法は同梱の[README.txt](packaging/README.txt)を参照してください。

## 開発コマンド

| コマンド | 動作 |
| --- | --- |
| `make test` | C++17で発音、IR畳み込み、モジュレーションのテストを実行 |
| `make demo` | C++17とFFmpegで out/BloomEP-Motion.wav を作成 |
| `make au` / `make vst3` | CMakeで各プラグインをビルド |
| `make doctor` | 開発ツール、GitHub CLIのログイン名とリモートを確認。ghの認証はビルドには不要 |

## v0.7 のモジュレーション

6スロットで Source、Destination、Amount、Scale by を選択します。固定ルートは無効です。初期状態は全スロット Off、Trem Depth と Chorus Mix は 0 です。ENV 1 は Motion ADSR、LFO 1 は Mod LFO。ENV 2 と LFO 2 は独立して設定できます。

- Source は ENV 1/2、LFO 1/2、Velocity、Key Tracking（MIDI 60中心、上下36半音で最大）、Random per Voice。
- Destination は Trem Depth、Trem Rate、Chorus Mix、Chorus Rate、Chorus Depth、Pan。Amount ±1でそれぞれ ±1、±8 Hz、±1、±3 Hz、±7 ms、±1。Scale by に ENV を選ぶと、変調の深さが各音のエンベロープに従います。
- 位相設定は次の打鍵から適用されます。Global は全音が共通の位相、Retrigger は打鍵ごとに位相ゼロ、Random Phase は打鍵ごとに異なる開始位相です。Random はエンジン準備時にシードを固定します。

デモはヘッドホン推奨。LFO 2 → Pan、Amount 0.95、Scale by ENV 2、DI、コーラスとトレモロなし。各8秒の前半が同時打鍵、後半が分散和音です。0秒からGlobal、8秒からRetrigger、16秒からRandom Phaseです。

## Macでのビルド

Xcode Command Line Tools、Git、CMake 3.22以上とネット接続が必要です。初回はJUCE 8.0.6を取得します。配布時にはJUCEのライセンス条件を確認してください。ターミナルで展開したBloomEPフォルダに移動し、次を実行します。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target BloomEP_AU --parallel 4
open build/BloomEP_artefacts/Release/AU
```

Logicを終了し、表示された Bloom EP.component を Finder の「移動 → フォルダへ移動」で開く
~/Library/Audio/Plug-Ins/Components/ にコピーします。必要なら再ログインしてから次を実行します。

```sh
auval -v aumu Blep Blab
```

Logic のソフトウェア音源トラックで AU Instruments → NekotgataSounds → Bloom EP → Stereo を選びます。VST3 が必要ならターゲットを BloomEP_VST3 に変更します。ビルド済みバイナリは含みません。Macでのビルド、auval、Logicでの保存復元は未検証です。

## 発音とエフェクト

32音のモード合成 → 各音のコーラス、トレモロ、パン → 合算 → Output。アンプとIRは一時的にバイパスしています。旧固定ルートやアンプ関連のホストパラメータは互換性のためIDと順序を保持していますが、音には反映しません。既存プロジェクトでは音が変わります。

- まず1行目で ENV 1 → Trem Depth、Amount +0.8、Scale by None を設定します。ENV 1 の Attack を長くすると打鍵後に徐々にトレモロが深くなります。
- LFO 2 → Pan、Amount +0.9、Scale by ENV 1 なら、各音のENV 1で左右の揺れの深さを制御できます。Source を Off にするとその行を無効化できます。
- BASE VALUES は変調前の値です。Trem Rate の変化を聴くには Trem Depth、Chorus Rate や Depth の変化を聴くには Chorus Mix を上げます。
- Tone で発音モデルを調整できます。ENV は変調専用で、音量の減衰は独立しています。CC64を踏んでいる間は離鍵してもENVのリリースを保留します。

## 基準音源（demo.cpp）

demo.cpp は5秒ずつ、Dmaj7に2秒後にE5を重ねたものと、同じE5を単独で鳴らしたものを出力します。DI、モジュレーションなし、出力補正 +9.31 dB。比較用WAVにはこの2区間の間に、A3の第3倍音だけを除いた検証用の5秒も挿入しています。この検証用の処理は製品の発音モデルには含めていません。

Round Voicing は低中音で第2倍音を強め、高音の第3倍音やそれ以上の成分を抑え、高音の余韻を短くします。アンプの入力レベルを下げて出力で補正し、キャビネット後段に1.69 kHzの6次ローパスを混ぜます。外部IRにもこの補正がかかります。DIでは発音モデル側の変化だけが残ります。画面収録の録音全体を参考にした設定で、実機単体の周波数特性を測ったものではありません。録音のサンプルは含みません。

Hammer Softness は打鍵直後の立ち上がりを緩め、第5・第7倍音の抑制を時定数80 msで解除します。金属的な非整数次の成分は打鍵直後を中心に減らします。第3倍音の係数と基音の減衰、Motion ADSRは共通です。

## 開発者向け

以下のDSPテストと試聴ファイル生成はJUCE不要です。外部WAVデコードと状態保存はプラグイン側で行うため、このテストには含まれません。

```sh
c++ -std=c++17 -O2 test.cpp -o test && ./test
c++ -std=c++17 -O2 verify.cpp -o verify && ./verify
c++ -std=c++17 -O2 demo.cpp -o demo
./demo | ffmpeg -f f32le -ar 48000 -ac 2 -i - comparison.wav
```


## ライセンス

Bloom EP のコードは [MIT License](LICENSE) です。ビルド時に取得する [JUCE](https://github.com/juce-framework/JUCE/tree/8.0.6) には独自のライセンスが適用されます。バイナリ配布時には依存ライブラリの条件も確認してください。

## 自動配布

mainへのpushでDSPテスト、Universalビルド、auval、ZIP展開後の署名と両アーキテクチャの検査が成功すると、main先頭のZIPとSHA-256チェックサムをGitHub Releasesに公開します。自動タグは `main-<コミットSHA>` です。節目のバージョンタグは別途決めます。PRでは公開せず検査まで行います。
