日本語 / English follows below.

日本語
------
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

初回読み込み時にmacOSの警告が出たら

この配布版はアドホック署名のみで、Appleの公証を受けていません。
Bloom EPを初めて読み込むときに、開発元を確認できないという警告が出る場合があります。
入手元とファイルの両方を信頼できる場合に限り、次の手順で許可してください。

1. 警告画面で「完了」をクリックします。
2. 「システム設定」→「プライバシーとセキュリティ」を開きます。
   macOS 12では「システム環境設定」→「セキュリティとプライバシー」→「一般」を開きます。
3. Bloom EPの「開く」をクリックし、確認画面で「このまま開く」を選びます。
4. Logic Proを再起動し、プラグインマネージャでBloom EPを選んで再スキャンします。

ボタンの表記はmacOSのバージョンによって異なる場合があります。
環境によっては、許可しても読み込めない場合があります。

削除するにはDAWを終了し、コピーしたファイルをゴミ箱へ移動します。
配布元 https://github.com/Shinpeim/BloomEP/releases

English
-------
Bloom EP for macOS 12 or later (Apple Silicon / Intel)

Installation and updates

1. Quit your DAW. Logic Pro only needs the AU version.
2. In Finder, press Shift + Command + G and enter the destination path
   below for the format you need. Copy the entire plug-in bundle into
   that folder. If you are updating, replace the previous version.

   AU    Bloom EP.component
         ~/Library/Audio/Plug-Ins/Components/

   VST3  Bloom EP.vst3
         ~/Library/Audio/Plug-Ins/VST3/

   Create the destination folder if it does not exist. If an older version
   is installed for all users in /Library/Audio/Plug-Ins/, make sure you
   have only one copy of each format installed.

3. Start your DAW. In Logic Pro, select the following on a software
   instrument track:
   AU Instruments → NekotgataSounds → Bloom EP → Stereo
   If you cannot find it, rescan it in Plug-in Manager.

If macOS displays a warning on first load

This release has only an ad hoc signature. Apple has not notarized it.
The first time you load Bloom EP, macOS may warn that it cannot verify
the developer.
Follow these steps only if you trust both the download source and the
file.

1. Click “Done” in the warning dialog.
2. Go to System Settings → Privacy & Security. On macOS 12, go to System
   Preferences → Security & Privacy → General.
3. Click “Open” next to Bloom EP, then choose “Open Anyway” to confirm.
4. Restart Logic Pro, select Bloom EP in Plug-in Manager, and rescan it.

Button labels may vary by macOS version.
Bloom EP may still fail to load on some systems.

Uninstalling

Quit your DAW and move the files you copied to the Trash.
Releases: https://github.com/Shinpeim/BloomEP/releases

ライセンスと対応ソース / License and corresponding source
AU・VST3はGNU AGPL v3、独自ソースはMITです。対応ソースを同梱しています。
ビルド手順はDISTRIBUTION.txt、ライセンス全文はLicenses/をご覧ください。
The AU and VST3 plug-ins are distributed under GNU AGPL v3. Original
Bloom EP source remains MIT-licensed. Corresponding source is included.
See DISTRIBUTION.txt for build instructions and Licenses/ for terms.
