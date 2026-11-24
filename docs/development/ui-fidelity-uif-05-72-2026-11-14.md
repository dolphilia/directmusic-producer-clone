# UIF-05-72 ルーラーの時間範囲とWave項目の選択

## 原版の観測

O。SEG-14の `wave-68-ruler-range.jpg` を目視した。4/4・96 px／小節で、第3小節の直前から第5小節の途中にかけて、ルーラーに濃紺から黒の帯が出る。帯の中の小節番号は白、外は薄黄色の地に黒。左端の赤い位置線とOffset 3.875秒が一致する。PChannel 1のレイヤーaにあるSfxCowは、時間範囲内でも青い波形で、StringsのPartには波形がない。単独で項目を選んだときの赤い波形は、照合済みの同じ文書の図を参照した。[原版の時間範囲](../../legacy/windows/docs/analysis/original-gui/figures/wave-68-ruler-range.jpg) · [原版のSfxCow単独選択](../../legacy/windows/docs/analysis/original-gui/figures/wave-32-cow-start-move.jpg) · [操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track-editing.md#無名レイヤー波形のドラッグと-part-の追加)

## macOS Release版の照合

L。UIF-05-71で保存した2 Part入りのSegment1を複製した。macOS 15.6.1、Retina 2倍、96 pt／小節、Grid、子窓最大化、停止中の条件で照合した。既存のルーラー描画とWave選択を使用した。[ルーラー描画](../../apps/desktop/src/editors/Timeline.cpp#L3378) · [ルーラーの操作](../../apps/desktop/src/editors/Timeline.cpp#L3546) · [Wave選択](../../apps/desktop/src/editors/Timeline.cpp#L3631)

| 操作 | 1280／900 ptで観測した結果 |
| --- | --- |
| ルーラーをドラッグ | 濃紺の帯はルーラー内に収まり、赤い位置線は第3小節の6 pt手前、Offsetは3.875秒。右端は第5小節から約60 pt。SfxCowの青い波形は両幅で同じ位置と色。1280 ptでは逆方向にドラッグしても開始位置は同じだった。[1280 pt](../../local/evidence/ui-fidelity/UIF-05-72/wide-range.jpg) · [900 pt](../../local/evidence/ui-fidelity/UIF-05-72/narrow-range.jpg) |
| SfxCowを直接クリック | Wave項目とそのPartが選択され、波形が赤くなり、濃紺の帯が消えた。900 ptでは項目選択後にルーラーをドラッグすると再び青に戻ることも確認した。[1280 ptの項目選択](../../local/evidence/ui-fidelity/UIF-05-72/wide-item.jpg) · [900 ptの項目選択](../../local/evidence/ui-fidelity/UIF-05-72/narrow-item.jpg) |
| ルーラーを単独クリック | 濃紺の帯が消え、編集位置がOffset 6.333秒へ移った。EditのUndo／Redoは両幅で無効だった。[1280 ptで解除](../../local/evidence/ui-fidelity/UIF-05-72/wide-clear.jpg) · [900 ptで解除](../../local/evidence/ui-fidelity/UIF-05-72/narrow-clear.jpg) · [編集メニュー](../../local/evidence/ui-fidelity/UIF-05-72/narrow-history.jpg) |

L。範囲を表示したまま両幅でCmd＋Sを実行した。保存したSegment1.sgpとProject、依存20文書を含む各22ファイルは入力とバイト一致。900 ptで保存したコピーを別プロセスで開くと、表示設定のカーソル5,952 ticksと両Part、レイヤーaの青い波形が復元され、ルーラーは範囲のない通常表示だった。Release CTestは145件成功。照合は停止中の表示、選択、保存と再読込を対象とした。[再読込](../../local/evidence/ui-fidelity/UIF-05-72/reopen.jpg) · [画素・SHA-256・プロセスの照合](../../local/evidence/ui-fidelity/UIF-05-72/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-72/ctest-release.log)

時間範囲、項目選択、解除と保存を現行実装で受入。高さと見出しはMacの共通ルーラーの24 ptと `Measure` を採用しており、原版図の約32 pxと左の小アイコンとは差がある。非選択のSfxCow名は原版図で黒、Macで青。次はProjectを閉じるときの保存確認と再起動後の復元を照合する。
