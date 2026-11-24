# UIF-05-44 WaveのForwardループとLoop Lock

## 原版の観測

O。ループのないSfxCowをZoom 1:64で開いた。Selection Lockを外し、Snap To Zeroをオンに戻して22,008〜33,010を選ぶ。Set Loop From SelectionでLoopがオンになり、Forwardで同じ両端が入った。選択を外すと赤い範囲が消え、14,853の赤線とステータスバーの時刻00.337が残った。上段のLoop Lockを入れて緑線を `(526, 143) → (458, 143)`、青線を `(629, 143) → (754, 143)` の順に動かすと、下段のカーソルを保持したまま両端が動いた。解放直後の緑・青の線上に同色の左右両矢印があり、押下中の途中経過は未観測。[Forward作成直後](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-16-forward-from-selection.jpg) · [緑の始点から移動](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-19-loop-lock-start-drag.jpg) · [青の終点から移動](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-20-loop-lock-end-drag.jpg)

D。配布物の `DLSDesigner.ocx` 5.3.0.900を静的に確認した。ループ端の確定処理はポインターの座標をサンプル境界へ変換し、Lock時は元の長さから反対端を計算する。今回のZoom 1:64と波形左端x=183では始点の解放位置が `(458−183)×64 = 17,600`、終点は `(754−183)×64−1 = 36,543`。青線の位置は終点を含む最後のサンプルの次の境界。クリックした14,848からは波形選択のスナップで14,853になり、配布版PCMは直前の2から−153へ変わる。[ループ端と座標変換の命令抜粋](../../local/evidence/ui-fidelity/UIF-05-44/loop-drag-disassembly.txt) · [波形選択の調査](ui-fidelity-uif-05-42-2026-11-14.md)

## macOS Release版の変更と照合

L。修正前の同じドラッグでは17,593〜28,595、25,536〜36,538となり、移動した端が近くのゼロ交差に吸着していた。通常の波形面ではポインター位置からループ端を確定するようにした。通常クリックでSnapオンなら波形選択の探索を適用し、カーソルのサンプル番号と時刻を表示する。追加のWave Toolsを開いたときは既存のドラッグとPCMスナップを使用する。[WaveEditor](../../apps/desktop/src/editors/WaveEditor.cpp) · [修正前後のアクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-05-44/ax.json)

L。ループなしWVPとmacOS 15.6.1のRetina 2倍環境を使い、1280／900 pt、Zoom 1:64で同じ操作を照合した。緑線は画面上の1,056→920 px、青線は1,262→1,512 pxへドラッグした。両幅で以下の値、Loop Lock中の灰色のLength、赤線の位置とステータスバーの保持を確認した。解放時のリサイズ対象をアクセシビリティで確認した。採取画像に操作ツールのポインターが写るため、Macカーソル自体の形と色は画像では未確認。浮動PropertiesはmacOS標準の外枠を使い、各ドラッグ後にF11で開き直した。[1280 ptのForward](../../local/evidence/ui-fidelity/UIF-05-44/main-forward.jpg) · [1280 ptの始点移動](../../local/evidence/ui-fidelity/UIF-05-44/main-start-wave.jpg) · [900 ptの終点移動](../../local/evidence/ui-fidelity/UIF-05-44/narrow-end-wave.jpg) · [900 ptのProperties](../../local/evidence/ui-fidelity/UIF-05-44/narrow-end.jpg)

| 操作 | Start | End | Length |
| --- | ---: | ---: | ---: |
| Set Loop From Selection | 22,008 | 33,010 | 11,003 |
| Loop Lock中に緑線を左へ | 17,600 | 28,602 | 11,003 |
| Loop Lock中に青線を右へ | 25,541 | 36,543 | 11,003 |

修正して受入。試験用の未保存編集を破棄し、WVP、PRO、両SGPは入力ハッシュと全件一致した。ReleaseビルドとCTest 145件が成功した。保存・別起動・Undoと音声はこのケースでは未検証。[操作・マーカー位置・ハッシュの照合](../../local/evidence/ui-fidelity/UIF-05-44/verification.json) · [CTest](../../local/evidence/ui-fidelity/UIF-05-44/ctest-release.log)
