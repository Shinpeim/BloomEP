# Bloom EP development

- 日本語でやりとりする。Logic Pro向けのステレオAUを先に検証する。VST3も同じソースから生成する。
- v0.6 は発音の基準。Round Voicing 0.88、Hammer Softness 0.68、Bell Damping 0.65。Tine Beatingは削除済み。倍音減衰と離鍵音を維持する。
- ダンパーは CC64 と鍵盤の両方に従う。発音モデルとダンパーはマトリクスの変調先にしない。各音の揺れを合算してから共通アンプとIRへ送る。
- 既存のホストパラメータIDと並び順を維持する。Engine.h の数値インデックスとの対応に注意する。オーディオ処理中のメモリ確保を避ける。
- DSPの変更後は make test を実行する。make demo はステレオの比較試聴用。生成した音源や個人のIR、認証ファイルをコミットしない。
- 次の検証はMacで make au、コンポーネントのインストール、auval -v aumu Blep Blab、Logicでの発音・ペダル・IRとマトリクスの保存復元。README参照。これらは0.7試作時点で未検証。
