# 新規ファイル・トラック追加・PChannelの一覧と拍子ダイアログの描画

新規ファイル、トラック追加、PChannel一覧の行と、共通の一覧枠・フォーカス点線をReskiaに接続した。拍子ダイアログの背景、Time SignatureとGridの枠・見出しにも同じ切替を使う。各一覧は既存の選択モデル、キーボード操作、文字幅と色指定を使う。[新規ファイル](../../apps/desktop/src/editors/NewFileDialog.cpp) · [トラック追加と拍子](../../apps/desktop/src/editors/SegmentCreation.cpp) · [PChannel](../../apps/desktop/src/editors/PChannelListDialog.h) · [共通一覧](../../apps/desktop/src/appearance/ProducerLook.cpp)

通常構成とReskia構成のarm64 Releaseを構築し、CTestは各159件成功。同じ署名済み候補を日本語・Retina 2倍・900 ptのAppKit窓で `PRODUCER_RESKIA_CONTROLS=0/1` に切り替えた。実行ファイルのSHA-256は `7a1c491e9e8885220ebc21ff8c408c2f566998cbbe9be616b67c97b395b7dc08`。ハッシュ、ビルドとCTest、スクリプト、画素・RIFF比較は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/remaining-dialog-choices/`、実機の画像・ログと素材は `local/reskia-dialog-choices.djtsNK/` に保存した。

## 新規ファイルとトラック追加

`local/evidence/gui02-start-length/input/` の `Start Length Proof.pro` と子文書を別々に複製した。入力 `Segment1.sgp` のSHA-256は `65f0ff1b8dccdb41a8c3e5e077643773d197407848331d4ac200d877ec890b32`。新規ファイルをCommand＋Nで開き、矢印で一覧を移動し、既定名を解除して名前が空の間はOKが無効になることを確認してEscで取り消した。

Command＋Shift＋Tでトラック追加を開いた。既定選択とShift＋↓でBand・Chordを選んだ状態を撮影し、一度Escで取り消した。再度同じ2行を選んで確定し、Undoで両方が消え、Redoで戻ることを確認した。Command＋Sで保存し、別プロセスで両方のトラックが見えることを確認した。`Segment1.sgp` は両方式で全バイト一致し、SHA-256は `c561e1a4f8914c8d9c44eaa6110b35bbd62bc31f3f466d8704c306e436084edc`。独立RIFF比較ではDMBTとChordトラックの2件が増え、既存のチャンクと他方のSegmentは入力と一致した。`check-choices.zsh`、`riff.json` と各方式の `edit/`、`reopened/` に記録した。[新規・追加操作の回帰基準](reconstruction-gui-segment-creation-2026-11-11.md)

## 拍子とPChannelの取消しと確定

保存後のSegmentで最初の拍子イベントを選び、F11からChange Time Signatureを開いた。スピンで4→5拍を確認し、Cancelして開き直すと4拍・分母4・4グリッドに戻った。Band1をTimelineから開き、Add/Remove PChannelsで17を追加した。17の選択と次候補18、Remove Selectedが有効になることを確認した。取消して開き直し、候補17に戻り、Remove Selectedが無効になった。両方式で同じ結果となり、保存済みSGPのハッシュを保持した。画像・AXログは `extras/`、実機操作は `check-choices-extras.zsh`。[拍子の既存受入](reconstruction-gui-tempo-meter-2026-11-11.md) · [Bandの既存受入](reconstruction-gui-band-editor-2026-11-12.md)

別の作業コピーで5/4とPChannel 17の追加を確定した。Undoで4/4と17未追加、Redoで5/4と17追加、別起動でも5/4と次のPChannel候補18を確認した。保存SGPは両方式で全バイト一致し、SHA-256は `d481ec75d2440aff36fee8c4c3f7d439b822426a00a38489f613115974711930`。独立RIFF比較で拍子の分子、拍子変更に伴う長さと第2小節のテンポ位置、Band1のPChannel 17だけの変更を確認した。手順と証拠は `check-choices-commit.zsh`、`commit-riff.json`、各方式の `commit/`。

保存後の3,072〜6,144 ticksを別々に書き出したWAVは全バイト一致し、SHA-256は `a9593983d986ce685fe95cc7f2fd8ed9041f5190d03ce36a0aa8d9542306efd7`。Core Audioの48 kHz実機診断は、両方式で累積56,826非ゼロフレーム、ピーク0.0366204、停止後0で一致した。WAVと実機結果は `commit/audio/` に保存した。

通常GUIで新規ファイル・トラック・PChannelの行、一覧枠・フォーカス、拍子固有枠のReskia CPUラスタをログで確認した。比較した一覧の縁、選択色の領域、拍子の枠は画素が一致した。文字の輪郭やフォーカスを含む範囲の画素差は `pixels.json` に残した。英語・別倍率、一覧のJUCE標準背景とスクロールバー、専用の配色パレットと警告は台帳で追試する。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
