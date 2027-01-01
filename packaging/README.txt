Bloom EP for macOS 12以降（Apple Silicon / Intel）

1. DAWを終了します。Logic ProではAUだけで使用できます。
2. Finderで Shift + Command + G を押し、以下のコピー先を入力します。
   必要な形式のファイルをフォルダごとコピーします。更新時は旧版を置き換えます。

   AU    Bloom EP.component
         ~/Library/Audio/Plug-Ins/Components/

   VST3  Bloom EP.vst3
         ~/Library/Audio/Plug-Ins/VST3/

   フォルダがない場合は作成してください。全ユーザー用の /Library/Audio/Plug-Ins/
   に旧版がある場合は、同じ形式が重複しないようにしてください。

3. DAWを起動します。Logic Proではソフトウェア音源トラックで
   AU Instruments → NekotgataSounds → Bloom EP → Stereo を選びます。
   見つからない場合はプラグインマネージャで再スキャンしてください。

警告が出たら
この配布版はアドホック署名のみで、Appleの公証を受けていません。
開発元を確認できないという警告が出た場合は、入手元とファイルを確認し、
信頼できる場合に限り「システム設定」→「プライバシーとセキュリティ」
（macOS 12では「システム環境設定」→「セキュリティとプライバシー」→「一般」）
で該当プラグインの許可ボタンが表示されていれば許可し、DAWを再起動して
再スキャンしてください。環境によっては読み込めないことがあります。

削除するにはDAWを終了し、コピーしたファイルをゴミ箱へ移動します。
配布元 https://github.com/Shinpeim/BloomEP/releases
