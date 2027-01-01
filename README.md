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

Bloom EPのコードは[MIT License](LICENSE)です。[JUCE](https://github.com/juce-framework/JUCE)には独自のライセンスが適用されます。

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

The Bloom EP code is available under the [MIT License](LICENSE). [JUCE](https://github.com/juce-framework/JUCE) is subject to its own license.
