# Bloom EP

[日本語](#日本語) · [English](#english)

## 日本語

Bloom EPは、AUとVST3に対応したエレクトリックピアノ音源です。

### インストール

対応環境はmacOS 12以降（Apple Silicon / Intel）です。

[最新版のZIP](https://github.com/Shinpeim/BloomEP/releases/latest/download/BloomEP-macOS.zip) · [インストール手順（同梱のREADME.txt）](packaging/README.txt)

### 開発

MacでのビルドにはXcode Command Line Tools、Git、CMakeが必要です。初回ビルド時にJUCEをダウンロードします。

| コマンド | 用途 |
| --- | --- |
| `make au` / `make vst3` | 各形式のプラグインをビルド |
| `make test` | DSPテストを実行 |
| `make demo` | 試聴用WAVを生成（FFmpegが必要） |
| `make doctor` | 開発環境とGitHub CLIの認証状態を確認 |

#### 旧設定との互換性

- 旧設定に `Trem Sync` がない場合は、`Per Note` として復元します。
- 外部IRを保存した旧プロジェクトでは内蔵IRを使用します。再保存時に外部IRの設定は引き継がれません。

### ライセンス

Bloom EPの[MIT License](LICENSE)は、Bloom EP独自のソースコードに適用されます。この許諾だけでプラグインのバイナリ全体をMITで配布できるわけではありません。

自作コードの複製物またはその重要な部分を再配布する際は、LICENSEにある著作権表示と許諾文を含めてください。

- **AU・VST3共通** — 配布には、組み込んだ[JUCE](https://github.com/juce-framework/JUCE)のライセンス条件も適用されます。
- **VST3のみ** — 使用したVST3 SDKのバージョンに応じた配布条件も確認する必要があります。

公開済みの配布物と配布当時の条件との照合は未完了です。[確認状況と今後の配布方針](LICENSE_AUDIT.md)をご覧ください。

## English

Bloom EP is an electric piano plug-in available in AU and VST3 formats.

### Installation

Bloom EP runs on macOS 12 or later (Apple Silicon / Intel).

[Latest ZIP](https://github.com/Shinpeim/BloomEP/releases/latest/download/BloomEP-macOS.zip) · [Installation instructions (included README.txt)](packaging/README.txt)

### Development

Building on a Mac requires Xcode Command Line Tools, Git, and CMake. The first build downloads JUCE.

| Command | Purpose |
| --- | --- |
| `make au` / `make vst3` | Build the plug-in in the corresponding format |
| `make test` | Run the DSP tests |
| `make demo` | Generate a demo WAV file (requires FFmpeg) |
| `make doctor` | Check the development environment and GitHub CLI authentication status |

#### Compatibility with older settings

- If saved settings omit `Trem Sync`, it defaults to `Per Note` on load.
- Older projects saved with an external IR use the built-in IR. Saving again discards the external IR setting.

### License

Bloom EP’s [MIT License](LICENSE) covers its original source code. That license alone does not authorize distribution of the entire plug-in binary under MIT.

When redistributing copies or substantial portions of Bloom EP’s original code, include the copyright and permission notices from LICENSE.

- **AU and VST3** — Distribution is also subject to the license terms of the [JUCE](https://github.com/juce-framework/JUCE) version included in the build.
- **VST3 only** — Distributors must also check the terms for the specific VST3 SDK version used.

The review of published binaries against the terms in effect at distribution is pending. See the [review checklist and plans for future releases](LICENSE_AUDIT.md) (in Japanese).
