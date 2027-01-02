# Bloom EP

[日本語](#日本語) · [English](#english)

## 日本語

Bloom EPは、AUとVST3に対応したエレクトリックピアノ音源です。

### インストール

対応環境はmacOS 12以降（Apple Silicon / Intel）です。

[macOS版の最新ZIP](https://github.com/Shinpeim/BloomEP/releases/latest/download/BloomEP-macOS.zip) · [対応ソースとライセンス](https://github.com/Shinpeim/BloomEP/releases/latest) · [インストール手順（同梱のREADME.txt）](packaging/README.txt)

Windows x64版（Experimental）はVST3のみで、WindowsのDAWでの実機動作は未確認です。[リリース一覧](https://github.com/Shinpeim/BloomEP/releases) · [Windows版のインストール手順](packaging/README-windows.txt)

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

Bloom EP独自のソースコードは[MIT](LICENSE)です。JUCEを組み込んだAU・VST3は[GNU AGPL v3](packaging/AGPL-3.0.txt)で配布します。VST3 SDK 3.8.0はMITです。

配布ZIPの `DISTRIBUTION.txt` に対応ソースの展開・ビルド手順、`Licenses/` に各ライセンスを収録します。[旧版](LICENSE_AUDIT.md)では同じリリースの `BloomEP-source-and-licenses.zip` を取得してください。旧版のVST3 SDK部分にはGPLv3が適用されます。

## English

Bloom EP is an electric piano plug-in available in AU and VST3 formats.

### Installation

Bloom EP runs on macOS 12 or later (Apple Silicon / Intel).

[Latest macOS ZIP](https://github.com/Shinpeim/BloomEP/releases/latest/download/BloomEP-macOS.zip) · [Corresponding source and licenses](https://github.com/Shinpeim/BloomEP/releases/latest) · [Installation instructions (included README.txt)](packaging/README.txt)

The experimental Windows x64 VST3 has not been tested in a Windows DAW. [Releases](https://github.com/Shinpeim/BloomEP/releases) · [Windows installation](packaging/README-windows.txt)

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

Bloom EP’s original source is [MIT-licensed](LICENSE). The AU and VST3 plug-ins incorporating JUCE are distributed under [GNU AGPL v3](packaging/AGPL-3.0.txt). VST3 SDK 3.8.0 is MIT-licensed.

See `DISTRIBUTION.txt` in the ZIP for corresponding source and build instructions, and `Licenses/` for notices. For [earlier releases](LICENSE_AUDIT.md), download `BloomEP-source-and-licenses.zip` from the same release. The earlier VST3 SDK portion is covered by GPLv3.
