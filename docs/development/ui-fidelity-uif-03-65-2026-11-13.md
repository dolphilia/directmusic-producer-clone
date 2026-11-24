# UIF-03-65 Clock Time選択中のReset

## 原版と比較条件

図31はRepeat 1、Clock Time 1000／5000 ms、灰色のMusic Timeが `2:1:1:0`〜`3:1:1:0`。図32ではクリックしたResetに点線のフォーカス枠が付き、Music Timeの先頭が `1:1:1:0` に戻る。Clock Timeはオンのままで、両端点を保持する。MacではUIF-03-64の未訂正対照を複製し、4/4・1拍4分割・2小節・120 BPM・TimeSigのみで、原版と同じ切替手順でReset前の状態を作った。本体は1280×828 ptと900×828 pt。比較画像は浮動Propertiesを391×200 ptに設定し、Retina画像を50%に縮小して原版の391×200 pxと並べた。[原版の手順と図31・32](../../legacy/windows/docs/analysis/original-gui/seg-10-properties-bounds.md#clock-time-looping) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-65/original.sha256)

## 修正と操作

修正前のReleaseはクリックでMusic Timeを全長に戻せた。TabでResetに移動した状態でSpaceを押すとResetが実行されず、点線のフォーカス枠も出なかった。既存の `ProducerDialogButton` を使い、図32の寸法に合わせて176×18 ptから152×16 ptに変更した。クリックまたはキーでResetした直後もボタンにフォーカスが残る。最終Releaseの通常幅でクリック、狭幅でEndからTabとSpaceを照合し、いずれもMusic Timeが `1:1:1:0`〜`3:1:1:0` に戻った。Undoで第2小節の先頭へ復帰し、もう一度Resetできた。比較図ではmacOSのタイトルバー、灰色の欄とスピンの描画、文字に差が残る。Spaceによる原版の実行は未観測。[修正前のTabフォーカス](../../local/evidence/ui-fidelity/UIF-03-65/narrow-reset-focus.jpg) · [原版とMacの比較](../../local/evidence/ui-fidelity/UIF-03-65/clock-reset-comparison.png) · [最終Releaseの操作記録](../../local/evidence/ui-fidelity/UIF-03-65/accessibility-release.json) · [実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

## 保存、再演奏、受入

クリックとSpaceで保存したSGPは全バイト一致した。Resetの前後で `segh` のMusic Time Loop Startだけが3072から0 ticksへ変わった。End 6144 ticks、Clock Timeの10000000／50000000（100 ns単位）、フラグ2、Repeat 1を保持した。別プロセスで同じ表示と無効状態を復元し、無変更再保存したPROとSGPのSHA-256は一致した。[RIFFとcallbackの検査](../../local/evidence/ui-fidelity/UIF-03-65/verification.json) · [別起動](../../local/evidence/ui-fidelity/UIF-03-65/release-reopen.jpg) · [再保存前後のSHA-256](../../local/evidence/ui-fidelity/UIF-03-65/click-reset.sha256)

48 kHzのCore Audio callbackで1回折り返し、Elapsed 9秒、終端Offset 5秒、7680 ticksで自然終了した。TimeSigのみのため非無音フレームは0。Release CTest 144件成功。S2の範囲WAVと文書SMFはUIF-03-64と全バイト一致し、候補ZIP内の実行ファイルもビルドと一致した。音響録音・聴取は未実施。図31・32のResetを修正して受入とし、図33〜35の桁あふれを次に照合する。[Core Audio callback](../../local/evidence/ui-fidelity/UIF-03-65/click-callback.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-03-65/ctest-release.log) · [S2のSHA-256](../../local/evidence/ui-fidelity/UIF-03-65/s2.sha256) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-65/release.sha256)
