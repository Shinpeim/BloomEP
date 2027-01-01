# macOS 配布物と対応ソース

## 現行の配布手順

Bloom EP 独自のソースには [MIT](LICENSE) を適用します。JUCE の [AGPLv3 選択肢](https://github.com/juce-framework/JUCE/blob/e929d107f59a7d14d826236bbe66fcc4ee46fdc8/LICENSE.md) を使い、組み合わせた AU・VST3 は [AGPLv3](packaging/AGPL-3.0.txt) で配布します。JUCE 8.0.18-security が含む [VST3 SDK 3.8.0](https://github.com/juce-framework/JUCE/blob/e929d107f59a7d14d826236bbe66fcc4ee46fdc8/modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt) は MIT です。

[配布スクリプト](scripts/package-source.sh) はビルドに使った JUCE のコミットと SDK を検査し、Bloom EP と JUCE のビルドに必要なソース、ライセンス、[再ビルド手順](packaging/DISTRIBUTION.txt) を同じ ZIP に収録します。依存更新時は SDK・第三者の表示条件と収録対象を再確認し、同梱ソースで両形式をビルドしてください。

## 2027-01-02 に確認した既存の GitHub Releases

[各リリース](https://github.com/Shinpeim/BloomEP/releases) の `BloomEP-source-and-licenses.zip` に対応ソース、ライセンス、ビルド手順を収録します。元の ZIP と一緒に保管・再配布してください。

全10件の ZIP の SHA-256 は公開値と一致しました。両バンドルの内部を含め、独立したライセンス文書は自作部分の LICENSE のみで、README.txt に対応ソースの案内はありませんでした。v0.6.0 のタグに対応する GitHub Release は確認されませんでした。

各タグの CMake 指定は [JUCE 8.0.6](https://github.com/juce-framework/JUCE/blob/51a8a6d7aeae7326956d747737ccf1575e61e209/LICENSE.md) で、各 VST3 の moduleinfo.json に SDK 3.7.12 と記録されています。[当時の SDK](https://github.com/juce-framework/JUCE/blob/51a8a6d7aeae7326956d747737ccf1575e61e209/modules/juce_audio_processors/format_types/VST3_SDK/LICENSE.txt) 部分には GPLv3 を適用し、AGPLv3 と GPLv3 の各第13条に従い組み合わせます。後発の MIT 版は旧版に適用していません。

この記録は GitHub Releases の調査・補完範囲を示します。過去の配布時点の適合性、各ライセンス第8条に基づく権利の状態や、他の経路での配布は別途確認が必要です。

| リリース | ソースコミット | 元の BloomEP-macOS.zip の SHA-256 |
| --- | --- | --- |
| v0.7.0 | fd53596044dc9f4749cd7625dc138cef27090475 | 66ea77a71cd6c3b4d2bf9cca122240d9a4711a7884b52ab2e0a3f8070fab8faa |
| f59eebd | f59eebda73164910ed1dd5a5ec953d21a86a49af | 13c01279bdb7dfabf003363c817ebe91165c2552406441e88d01e83c00ce0c83 |
| ef8d098 | ef8d09846dd3072a39ddcf254d865a36506b762f | c6b68b51c5b8bbf3fa409b6312c912b1d8d5347fd271965b88bfca5a98d34f79 |
| 9f9b562 | 9f9b562270bf56021247faaacf7ef7432dfa2a1c | 268f9fde01c4fb9ded6fdf62503c62b504e7cfb41c7d42d28ac9b596608350ef |
| 77645e8 | 77645e8a483ef13bc2e80fb28dfe8260913ce6f7 | 93231959c1c923606b7ea77124604b37d5544312700ef267c0dc77b95ff468dd |
| 614257b | 614257b4c2b8993549e274e886c71ccec022f717 | e4666fdcac572c41ed8d41927d45fad1ed73974f23e841f1a17241d7a53c0c9a |
| 5de233d | 5de233d9fa39a21cf89c6fd47b37a4327d827612 | c622b87aa2d2a5323044261a1464d4ca25addb0945adae3baa44ccfc91300c5a |
| 583f8e0 | 583f8e0d183a1c40f31abf1616382446df0858c0 | fd2112b96878a1f5ff33d2a5e73f77adf70e30fbda84ad1841733f5fef668de0 |
| 5057428 | 5057428335919e7a4448ba4697b74f12e0ed5762 | 4c761f4e3fb7d54e2f2d739f8fbb54a68c79228d668d74f799d89b1e855fd3d8 |
| 0d35f6f | 0d35f6ffba255eae00811cffc70e4d5bc4df2153 | 7f260438df36ca4e592c2268e74dd95789153799098ba73635814b16fdd156c5 |
