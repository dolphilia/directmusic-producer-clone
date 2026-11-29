# Var Switch Pointの混在チェックとPatternのPart追加

## Var Switch Pointの保存と復元

[混在の初回比較](macos-reskia-export-progress-backing-2026-11-29.md#次に引き継ぐチェックの混在表示)と同じarm64展開候補を使用した。実行ファイルのSHA-256は `ced3246d28a72a24fe209c4e6b79b7c77324774351661de5c22b16b66533c697`、ZIPは `33f629982c0cd8e5df8706e3a9df0d23bde77bb2ab22e160049cd77f61faf46f`。AppKit窓を有効にし、部品・編集面・AppKitバッキングの描画切替を旧方式はすべて0、Reskia方式はすべて1とした。両方式で英語、1280 pt、2倍を使用した。証拠の場所は外部ディスクの `scratch/reskia-marker-persist.NTFiLw/`。

UIF-06-37の `FarmGameProject.pro` を方式ごとに複製し、Treeで `SSBird.sgp` を開いた。PChannel 13のVar Switch Pointをクリックし、Command＋AとF11で複数選択のPropertiesを表示した。灰色だったEnter側のChord Changeをクリックし、Variation 2がまだ灰色の状態を確認した。その後Variation 2もクリックし、両欄の黒いチェックを確認した。Save File、Undo 2回、Redo 2回を実行し、各操作後にファイルを保存した。別起動で同じ選択を作り、両欄の黒いチェックが復元した。

| 保存段階 | 両方式の `SSBird.sgp` のSHA-256 |
| --- | --- |
| 入力とUndo 2回 | `cbe690342229d7fc23a8c249dcdb9dc72883e0a7ecd8aa59ac7ab5a8231fc954` |
| Chord Changeだけを変更、VariationだけをUndo、最初のRedo | `2f23b9210553e4579c6ce7acb4e2e51d456745b3e5a3211a3611363dd7725897` |
| 両欄を変更、最後のRedo、別起動 | `07918358c14ed0816488aeb5bba95be0b245265c88958166bf1c48018c3b68c4` |

RIFFを照合し、PChannel 13の4レコードのうち、位置12のChord Changeフラグと位置16の2レコードのVariationマスクが変わったことを確認した。残るバイトは入力と一致し、先行の保存結果とも全バイト一致した。入力の全22ファイルを照合した。Projectを閉じたあとの `FarmGameProject.pro` の差分はSSBird項目の `filh` のファイル時刻欄に限られた。Reskia側では、通常の表示・変更・別起動でチェックボックスのAppKitバッキングへの描画を記録し、その試行で観測した暗黙のJUCE描画・合成は0件だった。画像、AX、ハッシュとログは `marker-clipped-{legacy,direct}/{edit,reopened}/`、RIFF照合は `verify-marker.py` と `marker-verification.json`。[混在・一括編集の比較基準](ui-fidelity-uif-06-37-2026-11-15.md)

保存した各コピーを別プロセスで開き、Play From Startで実機Core Audioの48 kHz出力を確認した。再生中に両方式で音声フレームを生成し、コールバック欠落・期限超過・ルーティング欠落は各0件だった。値と画面は `marker-clipped-{legacy,direct}/playing/` の `playing.json` と `playing.png`。

`SSBird.sgp` をそれぞれ直接開き、変更前と変更後の0〜4608 tickを書き出した。48 kHz、172,800フレームの非無音WAV 4本は全バイト一致し、SHA-256は `aa618fa8ad702a320572e5f85725cf30ebf872f8b8a03a1fa4ab08605ca7b8d5`。この範囲ではマーカー設定によるPCMの変化を観測しなかった。書き出しと比較は `marker-wav/` と `marker-wav.py`。

## Add New Part DisplayとLink To Existing Part

専用PChannel欄の文字・選択・キャレット・ベベルに共通のReskia入力描画を適用した。子ダイアログの候補行に部品単位の描画切替を適用し、選択色と文字をReskiaで描く。既存の入力、キー操作、一覧と保存処理を利用した。[PChannel欄と候補行](../../apps/desktop/src/editors/Timeline.cpp#L173)

Git `d9ecc76d24957baf4ba44a608b47870a14746811` と作業差分からビルドしたarm64 ReleaseをZIPから展開し、署名とReskiaへのリンクを照合した。実行ファイルのSHA-256は `37cce9f9b7fc15422d71445190449b062dd360cc619e7cfbbba5138d1c1d9c79`、ZIPは `8ddd6846f42d4c98cf4fdb2df4c3abc7eefe7bfae5204f16a84b584a8a34827e`。変更した `Timeline.cpp` のSHA-256は `0710d05dfa24e40816a4e74c2e629ded4d1ab5e7daf17ce4230d20d8885d189e`。Reskia有効・無効の両構成でCTest各159件が成功した。ビルドと署名関連の記録は、上記の証拠ルートにある `part/` の `ctest-*.log`、`candidate.sha256`、`candidate-linkage.txt`、`source.sha256`。

同じ展開候補の両方式で、UIF-06-19の `FarmGameProject.pro` を別々に複製し、英語1280 pt、2倍で比較した。Treeから `SSBird.sgp` を開き、PatternロールをクリックしてOption＋Shift＋Return。最初に13全体が選択され、↑で14、既存の12を入力するとDisplay Existing PartRefが有効、0ではCreateとLinkが無効になった。13に戻してキャレットとLinkを確認した。子窓はPattern(11)を先頭に、次にPattern(12)を表示し、↓で選択が移動した。選択色の外接範囲は両方式で一致し、選択行の高さは26物理pxだった。その内側に文字の描画差があり、親窓の入力・候補行・ボタンの矩形はAXで一致した。画像と画素比較は `part/part-candidate-{legacy,direct}/edit/` と `part/visual.json`。[原版の候補窓と従来の保存値](ui-fidelity-uif-06-20-2026-11-15.md)

Escで子窓から親に戻り、Projectの全22ファイルはその時点で入力に一致した。再度Linkを開き、Returnで先頭を確定すると親の次候補が14になった。親を閉じて保存し、UndoとRedoの後にも保存した。Undo後は入力の `904c08f674b4b76c0e181042111149b91ed752a9ef2c089572630fdb6b1cf700` に戻り、Redo後は両方式とも `b260489dec6d61424cb658ee5169e02705a6a76fe9be5e183caf98e8f4ac750b` になった。保存したSGPは、11と13が同じPart GUIDを参照するUIF-06-20の保存物と全バイト一致した。別プロセスで開くと14が初期値となり、13を入力するとDisplay Existing PartRefが有効になった。通常操作でReskiaの入力欄と候補行がAppKitバッキングへ描かれ、対象ダイアログの試行で観測した暗黙のJUCE描画・合成は0件。証拠は `part/part-candidate-{legacy,direct}/{edit,reopened}/` のハッシュ・画像・AX・実行ログ。

保存した両コピーを別起動してPlay From Startを押し、48 kHzのCore Audioで非ゼロフレームの生成を確認した。外部コールバック欠落・期限超過・ルーティング欠落は各0件。別のオフライン試行では `SSBird.sgp` のリンク前後を0〜4608 tickで書き出した。両方式の4本は非無音の172,800フレームで全バイト一致し、SHA-256は `79604367f8ad9544c55b12e21e98a13e6d0669fcd3bf3a749d490fef3e03010f`。証拠は `part/part-candidate-{legacy,direct}/playing/playing.json` と `part/part-wav/`。

## 900 ptでの複数PartRefの候補

同じ展開候補で、UIF-06-24の11に2件の独立参照を持つProjectを別々に複製した。入力 `SSBird.sgp` のSHA-256は `b987c84b232171246ab4aca3c20e70e87d7caa24e34bf1f2388d23a87ce8652b`。英語900 pt、2倍で同じ入口から11を入力し、Choose Existing PartRefを開いた。未選択の白い2行と、Bird Editをクリックした選択状態を比較した。Returnで未選択のまま閉じた場合と、選択後にEscで取り消した場合の両方で、親の11と有効なChoose Existing PartRefに戻った。両方式でコントロールと候補行のAX上の矩形および表示文が一致し、全22ファイルが入力と一致した。Reskiaの候補行はAppKitバッキングに提示され、その試行で暗黙のJUCE描画・合成は観測しなかった。画像・AX・ログは `part/choices/part-candidate-{legacy,direct}/edit/`。[複数PartRefの比較基準](ui-fidelity-uif-06-24-2026-11-15.md)

## 更新した配布候補の回帰

配布候補で先行の範囲WAV 9ケースを両方式で書き出した。全18本は先行候補の出力と全バイト一致し、各試行の入力ハッシュを保持した。描画面作成を起動後の最初の1回だけ強制失敗させた試行では、明示的なJUCE描画1回、Reskiaのバッキング復帰を記録した。その後 `C to G.cdp` のChordmap Propertiesで仮入力の取消し、改名・Undo／Redo・保存と別起動を照合した。証拠は `part/integrated-audio/comparison.json`、`part/recovery/events.txt` と `part/recovery/direct/{edit,reopened}/`。

## Edit GUIDの表示と取消し

同じ配布候補の両方式で `Identity Proof.pro` を複製し、TreeでTargetを選び、F11 → Info → Edit GUIDを開いた。読み取り専用欄をクリックしてCommand＋Aで選択し、同じ現在値を取得した。最初はOKが無効で、Create New GUIDを押すと有効になった。Escで親に戻り、開き直すと元の値と無効なOKが復元した。4ファイルのハッシュは試行前後で一致した。入力 `Target.sgp` のSHA-256は `8dc8fc4901ad11ee2dbe7e26375e24f3315652b1d33d17c3616797122604f277`。共通アラートおよび入力欄のAppKitバッキングを記録し、Reskiaの通常試行で暗黙のJUCE描画・合成は観測しなかった。基準画像、AXと入力ハッシュは `part/guid/part-candidate-{legacy,direct}/baseline/`。[Infoと参照更新の比較基準](reconstruction-gui-info-2026-11-11.md)

両方式で再生成してOKを押し、Command＋Sで保存した。UndoとRedoの後も保存し、別起動で読み取り専用欄からそのコピーのGUIDを取得した。独立RIFF読取りでTarget、Projectの `filh`、CueのSegmentRef、Containerのリンク先が各段階で一致し、埋め込みコピーとVersion 1.42.0.0を保持した。Undo後の3文書は入力と全バイト一致し、両方式の確定済み3文書から各試行のランダムなGUIDを元の値に戻すと、入力と全バイト一致した。証拠は `part/guid/part-candidate-{legacy,direct}/{apply,reopened}/`、`part/guid/verify.py`、`part/guid/comparison.json`。

各Projectを別起動し、初期PrimaryのCueをPlay From Startで再生した。48 kHzの実機Core Audioで3072 tickを過ぎた時点にSegmentRefの起動を各1件、起動欠落・外部コールバック欠落・期限超過を各0件観測した。最初の試行でTreeのファイル行をダブルクリックすると折りたたまれてTargetがPrimaryに残ったため、別起動時のPrimaryがCueであることを確認して再生した。別に0〜4608 tickを書き出し、GUID変更前後の48 kHz、144,000フレームの非無音WAV 4本が全バイト一致した。SHA-256は `af3cf3e2d5ee61b752d7cd1706dceab1a5450fcfa52f8e32f5d91463db7c53b0`。証拠は `part/guid/part-candidate-{legacy,direct}/playing/cue-callback.json` と `part/guid/wav/comparison.json`。

全対象面を最終候補の実行ログに対応づける統合試験と、スクロール・ズームの応答差の評価を引き継ぐ。実機に列挙された画面はEV2785の1台だった。倍率の異なる2台の物理画面を用意し、展開候補のメイン窓、浮動Properties、Helpを倍率の異なる側へ移動して描画と操作を確認する。現在の物理画面の記録は `physical-displays.json`。既定切替は保留する。
