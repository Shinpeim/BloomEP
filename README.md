# Bloom EP 0.6 — Logic Pro 用ステレオ音源の試作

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

Logic のソフトウェア音源トラックで AU Instruments → Bloom Lab → Bloom EP → Stereo を選びます。VST3 が必要ならターゲットを BloomEP_VST3 に変更します。ビルド済みバイナリは含みません。Macでのビルド、auval、Logicでの保存復元は未検証です。

## 0.6 の試奏

32音のモード合成 → 各音のステレオコーラスとトレモロ → 各音の入力ゲイン → 合算 → 非対称ソフトクリップ → ハイパスとトレブル調整 → キャビネットIR。Mark I風の音を狙った独自の近似です。特定のアンプや鍵盤の実測モデルではありません。0.5と同じプラグインIDを使うので、比較する場合は旧版を別途保管してください。旧曲の音色は変わります。Tine Beating の発音処理とパラメータを削除し、Round Voicing の初期値は0.88です。旧版のオートメーションの互換性は未検証です。

- 最初は Amp Mix を0にして、Tine（金属的な余韻）、Bark（強打時の奇数倍音）、Pickup offset（第2倍音の符号と量）、Damper（離鍵時の短い振動）を調整します。完全な素音にするには下記の揺れも切ります。
- Amp Mix を1に戻し、Cab IR Mix を0と1で比較してください。Velocity to Drive は各音のアンプへの入力を打鍵に応じて調整します。アンプ自体は全音共通です。強い歪みには折り返しが生じ得ます。
- Motion ADSRは音ごとに発音時から動き、CC64が上がるまでリリースを保留します。音量のリリースは独立で短めです。Mod LFO は共有の正弦波です。ENV と LFO の各量は基準値に加算します。速度はHz、深さは0〜1です。
- Velocity to Trem / Chorus / Attack には (ベロシティ÷127 − 0.6) を掛けて加算します。初期設定では強打ほど揺れが浅く、立ち上がりが遅くなります。揺れを切るには Trem Depth、Chorus Mix、ENV・LFO・Velocity から深さとMixへの量をすべて0にします。

## IR

Load WAV IR からモノまたはステレオのWAVを選択します。8〜192 kHz、250 ms以下、1 MiB以下。ステレオは左右独立処理です。長すぎるIRは拒否します。先頭の無音は維持し、レベルは自動正規化しないので、最初は音量を下げてください。読み込み時に畳み込みの履歴をリセットするため、無音時に切り替えてください。読み込んだWAV自体をプラグイン状態に埋め込む設計です。第三者のIRを含むプロジェクトの共有時は利用条件をご確認ください。

Internal は合成したスピーカー応答に戻します。Studio12-synthetic.wav は同じ式で生成した48 kHzの動作確認用IRです。48 kHzの空のプロジェクトで読み込み、内蔵時と比較できます。Logicを再起動してプロジェクトを開き、IR名の復元も確認してください。

## 比較音源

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
