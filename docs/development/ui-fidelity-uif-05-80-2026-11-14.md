# UIF-05-80 Wave PropertiesのEnd固定とLength固定

## 原版の観測

O。SEG-14の追試3枚を個別に目視した。Endの鍵を閉じるとEndの数値欄が灰色になり、Lengthを編集できる。StartのBeat上矢印で `3:1:1:0` から `3:2:1:0` に進むと、Endは `3:4:1:-79` のまま、Lengthは63,882から41,832サンプルになった。Sourceの終端は `4:1:1:-79`。Lengthの鍵に切り替えてもう1拍進めると、Start `3:3:1:0`、End `4:1:1:-79`、Length 41,832サンプルになり、波形が1拍右へ移った。両操作で更新したBeatの数値に選択表示がある。[Endの鍵](../../legacy/windows/docs/analysis/original-gui/figures/wavef-12-end-lock.jpg) · [End固定の短縮](../../legacy/windows/docs/analysis/original-gui/figures/wavef-13-end-lock-truncate.jpg) · [Length固定の移動](../../legacy/windows/docs/analysis/original-gui/figures/wavef-14-length-lock-move.jpg) · [原版の時刻と保存値](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track-followup.md#endlengthoffset-by)

## macOS Release版の変更と照合

L。FarmGameProjectの検証用入力を複製し、4/4、120 BPM、120 pt／小節で比較した。修正前もロック切替、波形、サンプル数、保存値は一致した。鍵の開閉の輪郭が似ており、上矢印を押した後に数値をそのまま入力できる選択表示がなかった。コンパクトな鍵の開閉を輪郭で描き分け、Music Timeのスピンで確定した欄へフォーカスを移し、新しい数値を選択するようにした。時刻の計算と履歴は既存の経路を使用した。[修正前のEnd固定](../../local/evidence/ui-fidelity/UIF-05-80/wide-end-shortened.jpg) · [スピンと鍵の描画](../../apps/desktop/src/editors/WaveEditor.cpp#L915) · [範囲の更新](../../apps/desktop/src/editors/WaveEditor.cpp#L1534)

L。1280／900 ptで、End固定ではEndの4欄とスピンの無効状態、Length固定ではLengthの4欄とスピンの無効状態を確認した。それぞれBeat上矢印1回で即時反映し、選択されたBeat、両端の時刻、41,832サンプル、音源の63,868サンプルを確認した。両幅で短縮と移動がTimelineに反映され、900 ptでUndoすると短縮直後へ、Redoすると1拍移動後へ戻った。別プロセスから同じProjectを開き直して、Start `3:3:1:0`、End `4:1:1:-79` と41,832サンプルを確認した。[1280 ptのEnd固定](../../local/evidence/ui-fidelity/UIF-05-80/wide-final-end-shortened.jpg) · [1280 ptのLength固定](../../local/evidence/ui-fidelity/UIF-05-80/wide-final-length-moved.jpg) · [900 ptのEnd固定](../../local/evidence/ui-fidelity/UIF-05-80/narrow-final-end-shortened.jpg) · [900 ptのLength固定](../../local/evidence/ui-fidelity/UIF-05-80/narrow-final-length-moved.jpg) · [Undo](../../local/evidence/ui-fidelity/UIF-05-80/narrow-final-undo.jpg) · [Redo](../../local/evidence/ui-fidelity/UIF-05-80/narrow-final-redo.jpg) · [別起動](../../local/evidence/ui-fidelity/UIF-05-80/reopen-properties.jpg)

L。`waih` を独立に調べ、End固定後は物理開始・論理開始が6,912 tickで長さ1,457 tick、Length固定後は両開始が7,680 tickで長さ1,457 tickと確認した。両幅とも入力との差はSfxCowのこの3欄だけで、原版の記録値と一致した。依存20ファイルはバイト一致し、Projectの差はSegment1の更新時刻のみ。Release CTestは145件成功。[RIFFと操作結果の検査](../../local/evidence/ui-fidelity/UIF-05-80/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-80/ctest-release.log)

修正して受入。鍵は原版の開閉が識別できる形を描き起こした。浮動窓の高さ、数値の配置・選択色には差が残る。Macの鍵はPropertiesの編集状態で、別起動時のLength固定は初期状態。次は窓右下のドラッグとOffset Byの反映・復元を照合する。
