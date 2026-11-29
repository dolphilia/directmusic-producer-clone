# 展開候補でのPChannel・一括編集・配色・警告の統合試験

同じarm64展開候補の実行ファイルSHA-256 `701168a749650ace75e47f9af02add4921ac7c811393e95685ee75422367b069` とバンドル署名を照合した。両Release構成のCTest各159件と強制失敗・復帰は同じ候補の先行記録を引き継ぐ。AppKit窓を両方式で使い、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_APPKIT_RESKIA_FRAME` を旧方式で0、Reskiaで1にした。画像、AX、ログと作業コピーは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-dialog-integration.qHIxWC/` に保存した。各操作は同ルートの `entry.zsh` と下記の操作スクリプトから再実行できる。[先行候補の構築と復帰試験](macos-reskia-timeline-paint-cost-2026-11-29.md) · [直前の統合試験](macos-reskia-specialised-integration-2026-11-29.md)

## PChannelの追加と一覧

BandとChordを追加済みの `Start Length Proof.pro` を日本語900 ptで開き、Band1のAdd/Remove PChannelsを表示した。同じEV2785上で2倍から等倍へ切り替え、一覧の初期表示、無効なRemove Selected、候補17の選択を比較した。選択行と背景の比較領域は初期と追加時の各504画素が両方式で一致した。追加すると候補が18になり、Remove Selectedが有効になった。Cancelで17に戻り、入力ハッシュを維持した。再度追加してOK、Undo／Redoで17／18を往復した。保存後に2倍へ戻し、別プロセスでも次の候補18を確認した。一覧の行、枠、フォーカスがReskiaからAppKitへ出力された。証拠は `pchannel-segment-{direct,legacy}/{edit,reopened}/`、`pixels/pchannel-*.json`、`pchannel-actions.zsh`。

入力の `Segment1.sgp` は `c561e1a4f8914c8d9c44eaa6110b35bbd62bc31f3f466d8704c306e436084edc`、保存後は両方式とも `4ba510eafc8265e3da7d87c370b783446b6989fe450ea084e3f687cb16430fe7`。独立RIFF比較でBandの `lbin/bins` が1件増えた。結果は `pchannel-checked-riff.json`。[PChannelの個別受入](macos-reskia-dialog-choices-2026-11-29.md#拍子とpchannelの取消しと確定)

## Velocity・Quantizeと保存確認

`local/evidence/wgui-9ceedcdd/WGUI-11-04/input/` の `Batch Study.pro` を英語1280 ptで開いた。Velocityでは2倍と等倍でAXの値と操作領域を比べ、未選択時のSelected Notesと逆転した90〜80の範囲でのOKが無効になることを確認した。Cancel後のOffsetを照合し、All Partsで85〜85を確定した。Undo後の保存で入力SGPと一致した。Redoの保存確認ではCancelを押す間と解放後を採取し、ディスク上のハッシュを保持した。開き直してYes Allで保存した。

QuantizeではDivide Beat intoの独立ポップアップを開き、矢印キーとReturnで2を選んだ。All PartsのStart TimeとDurationをオンにし、Strength 33を保存した。Undoで入力SGPと一致し、Redoで編集を復元した。別プロセスで両文書を開いた。保存確認の本文と警告アイコンおよびポップアップの背景と項目はReskiaからAppKitへ出力された。証拠は `verified-batch-{direct,legacy}/{edit,reopened}/` と `batch-actions.zsh`。

独立したイベント比較でVelocity、Quantizeとも対象6音だけが変更され、先行試験の結果と一致した。入力と保存SGPのSHA-256は以下の通り。結果は `batch-riff.json` と `verified-batch-events.json`。[一括編集の個別受入](macos-reskia-batch-warnings-2026-11-29.md)

| 文書 | 入力 | 両方式の保存後 |
| --- | --- | --- |
| Velocity Study.sgp | `5ae402afa5eee497ddbe0a218482c3c724d731f17b7e804d2a93721395ef43fd` | `904f9176b53c52aec4016b34ee29d6be39b95fb5a2ad2721de59b10dd01311f8` |
| Quantize Study.sgp | `52dfa3b214847baad53ebf1d18eb97efc8f206942c33593db4721ac94068a0a2` | `474704564dfbebd4acc0d8dd606a39d70537478a09683443ee9acf310f2a6540` |

## ノートのRGB入力

`local/evidence/wgui-9ceedcdd/WGUI-14-01/inputs/` の `Part Study.pro` を英語1280 ptで開いた。`ColorStudy.sgp` の第2 PartでF11、PartのUnselected、Define Custom Colorsを順に開いた。同じ画面の2倍と等倍でAXの値と操作領域が一致した。TabでRGBを入力するとプレビューとスライダーが `247B5A` に対応し、Cancelで `0A0AFF` と入力ハッシュを維持した。カスタム色1に加えて確定し、Undoで入力SGP、Redoで編集SGPを保存した。2倍に戻し、別プロセスで `247B5A` を確認した。通常ログで配色窓のReskiaからAppKitへの描画を確認した。証拠は `verified-colour-{direct,legacy}/{edit,reopened}/` と `colour-actions.zsh`。

入力 `ColorStudy.sgp` のSHA-256は `bdc1ed94c861b4e7a458e612a962b589ebde0af8a5e76c37d0db27a6fa17a32b`、両方式の保存後は `2747f26e279e504e90d49ccd8ddc6874eced9f2920cf97f4c88f275b6a90a016`。独立RIFF比較でPartの `pprc` のRGB 3バイトだけが変わった。結果は `colour-riff.json`。

## 時計時刻の警告

`local/evidence/gui02-start-length/input/` の `Start Length Proof.pro` を英語900 ptで開いた。Segment1でF11からLoopを選び、Repeatを1、Clock Time Loopingを有効にしてClock Time Startに `-1` を入力した。「Enter a nonnegative number.」を閉じると入力欄へフォーカスが戻った。Escと2回のUndo後に保存し、`Segment1.sgp` の入力SHA-256 `65f0ff1b8dccdb41a8c3e5e077643773d197407848331d4ac200d877ec890b32` を両方式で維持した。Reskiaによる背景と本文のAppKitバッキングへの出力を通常ログで確認した。証拠は `verified-clock-{direct,legacy}/edit/`、`clock-actions.zsh`、`clock-riff.json`。

上記4ケースのProjectファイルを独立RIFF比較したところ、描画方式間の差分は子文書参照の `filh` の更新時刻フィールドに限られた。[保存時刻の書式](../../modules/formats/src/project.cpp#L241)

## オフラインWAVとCore Audio

編集後の別コピーを使い、PChannelは3072〜6144 tick、一括編集は0〜9216 tickを48 kHzで書き出した。各WAVは両方式と先行試験で全バイト一致した。別の実機Core Audio診断では両方式で発音と再演奏を確認した。ピークはケースごとに一致し、両方の停止後は0だった。非無音フレーム数には停止を要求する時間に依存する差があった。証拠は `audio.zsh` と `audio/{pchannel,velocity,quantize}-{direct,legacy}/`。

| ケース | WAVのSHA-256 | Core Audioピーク |
| --- | --- | --- |
| PChannel | `fecfba923b4750cbfc5f18eb95de9bbd1f6d3dd7b1153b8d6dfba0502e202f31` | 0.0366204 |
| Velocity | `1d6acf53cc297f0a161298b167edd6b894cbadf0d5348794d4b35b9d3f181e46` | 0.0209362 |
| Quantize | `2492a2db94db0fe46eee2b6def50b49b9697e4a14819930d861eecfcae6978bc` | 0.0153339 |

## 通常経路の集計

先行の通常25実行に、PChannel、VelocityとQuantize、配色の編集と別起動、時計時刻警告の7実行を追加した。同じ展開候補の通常32実行で描画名130件を識別し、この範囲で暗黙のJUCE描画・合成と分類できない描画ログ行は0件だった。集計は `coverage.py` と `covered-routes.json`。FileOutputの衝突と空DLSの警告は候補別の追試を残す。異なる倍率の物理ディスプレイ間の移動と全対象面の統合受入も引き継ぐ。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
