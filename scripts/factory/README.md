# Bloom EP の Issue 自動開発実験

[設計と実験項目 #16](https://github.com/Shinpeim/BloomEP/issues/16) の Mac 用試作です。
実行する Mac は1台に限定してください。状態はローカルに保存されます。

## 起動

Python 3.10 以降、Git、gh、ChatGPT でログインした Codex CLI、Orca、Xcode、ffmpeg を使います。
Orca にこのチェックアウトを登録して起動しておきます。PATH に orca がなければ
`/Applications/Orca.app/Contents/Resources/bin/orca` などの同梱版を探します。
既存の作業と分け、常駐中はこのチェックアウトのブランチを切り替えないでください。

リポジトリ直下で次の順に確認できます。

```sh
python3 scripts/factory/test_factory.py  # 一時リポジトリでのオフライン試験
python3 scripts/factory/factory.py       # 接続確認と新規候補の一覧。GitHub への書き込みなし
python3 scripts/factory/smoke.py         # 任意。Orca で読み取り専用の Codex を1回起動
```

次のどちらかを実行すると、既存分を含む対象 Issue への着手、コメント、push、
Draft PR 作成・更新、同一実験の他案のクローズが有効になります。自動マージはしません。

```sh
python3 -u scripts/factory/factory.py --once   # 1巡、最大1件の作業
python3 -u scripts/factory/factory.py --watch  # 1巡後に60秒待機して繰り返す
```

## 受付と判断

- origin、GitHub 所有者と gh のユーザー ID を照合します。本人の open Issue を古い順に処理します。
  #16、idea、verification、factory:blocked、factory:running、factory:review は除外します。
  この試作は状態ラベルを自動作成せず、下記のローカル台帳を使います。
- Planner と Coordinator が完了条件を整理します。質問を投稿した場合だけ、その後の本人の Issue コメントで計画を再開します。
- 同じ main のコミットから案ごとに worktree を作ります。Orca のローカル端末で個別の codex exec を起動し、
  Python が構造化した結果を次の役割へ渡します。Developer だけに作業場所への書き込みを許可します。
  変更対象は C++、ヘッダー、Markdown、HTML、テキストに限定し、AGENTS.md、CMakeLists.txt、
  motion.cpp、隠しディレクトリ直下の変更などは停止します。秘密情報を Issue や作業場所に置かないでください。
- make -B test と DSP 変更時の make -B demo は codex sandbox 内で実行します。
  Xcode が標準パスにあれば同梱 SDK を指定します。Reviewer と QA は独立して確認し、Coordinator が指摘を判断します。
  CI では対象 SHA の test と macOS plugins（AU・auval・VST3 を含む）を照合します。
- CI 成功後、本人の PR コメント・レビュー本文・行コメントの行頭にある `/fix 変更内容` だけを処理します。
  例は `/fix この方向でもう少し柔らかく` です。投稿 ID ごとに1回、対象ブランチに追記します。
  試聴、Logic での検証、採否の理由の記録、マージは人が行います。採用後も Issue は自動で閉じません。
- 同時1件、Mac の日付で新規3件/日、最大3案、自動修正は各案累計2回、作業時間は累計60分が上限です。
  待機時間を除き、実行中のスリープは含みます。通信処理や終了処理で超過することがあります。
  週間残量が70%以上ならレビューと QA を並列実行、50%以上70%未満なら直列、
  30%以上50%未満なら1案まで、30%未満・取得不能・期限切れなら次の起動を保留します。
  API キーの引き継ぎ、クレジット購入は行いません。

## 停止と復旧

待機中に Ctrl-C で停止し、同じコマンドで再開します。
`~/Library/Application Support/BloomEPFactory/jobs.json` に Issue、共通 SHA、案、PR、処理済み ID、
所要秒数、修正回数、回答と修正依頼の件数、レビュー指摘と差し戻し対象、開始・終了残量を記録します。
残量差は他の利用や週間リセットも含む概算です。同じ場所の `<Issue番号>/` に worktree と
比較用の base.wav、1.wav などを保存し、修正時に対象の WAV を更新します。

ready は着手・残量待ち、running は処理中、question は回答待ち、watch は CI・修正・マージ待ち、
blocked は要確認、done は監視終了です。実行中断時は重複防止のため次回 blocked になります。
Orca の残存端末、git worktree list、各案の git status、GitHub 上のブランチと PR を確認してください。
自動復旧は行いません。公開済みなら既存 PR で手動継続し、未公開分をやり直す場合は
元 Issue を閉じて別 Issue として起票してください。台帳の削除は二重処理につながります。
