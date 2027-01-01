# Bloom EP

[日本語](#日本語) · [English](#english)

## 日本語

Bloom EPは、音ごとにトレモロ、コーラス、パンを独立してコントロールできるRhodes系のエレピ音源です。AUとVST3に対応しています。

### インストール

macOS 12以降（Apple Silicon / Intel）に対応しています。Logic ProではAUを使います。

[最新版のZIPをダウンロード](https://github.com/Shinpeim/BloomEP/releases/latest/download/BloomEP-macOS.zip)して展開し、同梱の[README.txt](packaging/README.txt)に従ってインストールしてください。Apple未公証のため、警告が出た場合の手順も同梱しています。

### 使い方

画面上部のプリセットメニューで「Surge Rich」を選び、和音を押さえたまま高音で短いメロディを弾いてみてください。伸ばした和音には徐々にトレモロがかかり、メロディは一音ずつまっすぐに立ち上がります。

どのプリセットを選んでも、AMPとOutputを含む全パラメータがその音色の設定に切り替わります。

全体に一定のトレモロをかけるには、次の3音色をお試しください。いずれも3.8 Hz、深さ40%、左右の位相差0°で、AMPはMix 0%です。

- **Trem Bell** は硬めのタッチで、打鍵直後に明瞭なベルの響きが立ちます。
- **Trem Classic** は自然な粒立ちで、和音でも一音ずつの輪郭が残ります。
- **Trem Warm** はアタックとベルを抑えた、丸く温かい音です。

BASE VALUES の「Trem Sync」を Shared にすると、全音が共通の周期で揺れます。ペダルで低音を残して高音を重ねても、揺れの周期は打鍵でリセットされません。速さは Trem Rate Hz で決まり、Shared ではマトリクスの Trem Rate への変調は効きません。Trem Depth への変調は音ごとに効きます。「Trem Phase」は左右の位相差です。既存の7音色と旧設定では、従来どおり打鍵ごとに揺れが始まる Per Note が選ばれます。

「Original」を選ぶと、AMPとOutputを含む全パラメータが起動時の値に戻ります（Mix 0%、Output −6 dB）。

Tone画面のAMPでMixを上げると、DI音にアンプ音が加わります。初期値は0%です。Driveで歪み、Trebleで高域を調整できます。Speakerはアンプのライン音（0%）と内蔵キャビネットIRを通した音（100%）のバランスです。「Surge Rich」はMix 0%、Output −6 dBです。

旧バージョンで外部IRを保存したプロジェクトも内蔵IRで再生されます。再保存すると外部IRは引き継がれません。

「Velvet」では、各音のコーラスが0.75 Hzで揺れ、打鍵から0.65秒で40%まで深くなります。「Crystal」では、音域に応じて定位が左右に広がり、各音のトレモロが1.2秒かけて6.4 Hzから1.6 Hzまで減速します。「Pillow」では、弱く弾いた音ほどゆっくりしたトレモロが深くかかり、ベロシティ99以上では揺れません。「Ice Bell」では、各音が異なる位相で左右に動き、打鍵から0.38秒でパンの変調量が80%に達します。強く弾くほどコーラスのミックス量が増え、最大55%になります。「Reverse Pickup」では、音ごとに速さの異なる緩やかな音程の揺れに、6.2 Hzの細かな揺れを重ねています。音量は同じ試聴フレーズのラウドネスを基準に調整しています。

ダンパーペダルを踏むと（CC64の値が64以上）、演奏に応じて共鳴が加わり、鍵盤から指を離しても音が自然に減衰しながら続きます。ペダルを離すと共鳴が薄れ、指を離した音だけがリリースに移ります。押さえている音はそのまま続きます。Damperで離鍵音の大きさを調整できます。

### 開発

MacでのビルドにはXcode Command Line Tools、Git、CMakeが必要です。初回ビルド時にJUCEをダウンロードします。

| コマンド | 用途 |
| --- | --- |
| `make au` / `make vst3` | 各形式のプラグインをビルド |
| `make test` | DSPテストを実行 |
| `make demo` | 試聴用WAVを生成（FFmpegが必要） |
| `make doctor` | 開発環境とGitHub CLIの認証状態を確認 |

### ライセンス

Bloom EPのコードは[MIT License](LICENSE)です。[JUCE](https://github.com/juce-framework/JUCE)には独自のライセンスが適用されます。

## English

Bloom EP is a Rhodes-style electric piano instrument with independent control over tremolo, chorus, and panning for each note. It supports AU and VST3.

### Installation

Bloom EP runs on macOS 12 or later (Apple Silicon / Intel). Use the AU version in Logic Pro.

[Download the latest ZIP](https://github.com/Shinpeim/BloomEP/releases/latest/download/BloomEP-macOS.zip), unzip it, and follow the instructions in the included [README.txt](packaging/README.txt). Apple has not notarized the plug-in. The file also explains what to do if macOS displays a warning.

### Playing Bloom EP

Select **Surge Rich** from the preset menu at the top of the window. Hold a chord and play a short melody above it. Tremolo gradually fades in on the sustained chord, while each melody note starts with a steady tone.

Selecting a preset loads all of its parameter settings, including AMP and Output.

For a steady tremolo across all notes, try these three presets. All three use a rate of 3.8 Hz, a depth of 40%, a left–right phase offset of 0°, and an AMP Mix of 0%.

- **Trem Bell** has a firmer attack with a clear bell tone that rings out as soon as you strike a key.
- **Trem Classic** has a natural attack that keeps individual notes distinct even in chords.
- **Trem Warm** has a warm, rounded sound with a softer attack and a more subdued bell tone.

Set **Trem Sync** to **Shared** under BASE VALUES to keep all notes on the same tremolo cycle. If you sustain a low note with the pedal and play higher notes over it, the new notes join the cycle without restarting it. Trem Rate Hz sets the speed. In Shared mode, matrix modulation of Trem Rate has no effect, while modulation of Trem Depth still works independently for each note. Trem Phase sets the phase offset between the left and right channels. The seven existing presets and settings saved in earlier versions still use **Per Note**, which starts a new tremolo cycle with each keystroke.

Select **Original** to restore all parameters, including AMP and Output, to their startup values (Mix 0%, Output −6 dB).

In the AMP section of the Tone screen, raise Mix from its default of 0% to blend the amp sound into the direct (DI) signal. Drive controls distortion and Treble adjusts the high end. Within the amp signal path, Speaker controls the balance between the amp’s line output and the signal processed through the built-in cabinet impulse response (IR). At Speaker 0%, the amp path carries only the line output. At Speaker 100%, it carries only the signal processed through the cabinet IR. When Mix is below 100%, the final output also includes the DI signal. **Surge Rich** uses Mix 0% and Output −6 dB.

Projects saved with an external IR in older versions now play back using the built-in IR. Saving the project again discards the external IR setting.

- **Velvet** applies chorus to each note at 0.75 Hz. The depth reaches 40% in 0.65 seconds after you strike the key.
- **Crystal** spreads notes across the stereo field according to pitch. Each note’s tremolo slows from 6.4 Hz to 1.6 Hz over 1.2 seconds.
- **Pillow** applies slow tremolo that gets deeper the more softly you play. At velocities of 99 and above, there is no tremolo.
- **Ice Bell** pans each note back and forth with a different starting phase. Pan modulation reaches 80% in 0.38 seconds. The harder you play, the higher the chorus mix, up to 55%.
- **Reverse Pickup** layers a fine 6.2 Hz pitch oscillation over a slow pitch drift whose rate varies from note to note.

Preset levels were adjusted using the loudness of the same demo phrase as a reference.

Press the sustain pedal (CC64 at 64 or higher) to add resonance that responds to your playing. Notes continue to decay naturally after you lift your fingers. When you lift the pedal, the resonance fades and only notes whose keys you have released enter the release stage. Notes you are still holding continue to sound. Use Damper to adjust the volume of the key release sound.

### Development

Building on a Mac requires Xcode Command Line Tools, Git, and CMake. The first build downloads JUCE.

| Command | Purpose |
| --- | --- |
| `make au` / `make vst3` | Build the plug-in in the corresponding format |
| `make test` | Run the DSP tests |
| `make demo` | Generate a demo WAV file (requires FFmpeg) |
| `make doctor` | Check the development environment and GitHub CLI authentication status |

### License

The Bloom EP code is available under the [MIT License](LICENSE). [JUCE](https://github.com/juce-framework/JUCE) is subject to its own license.
