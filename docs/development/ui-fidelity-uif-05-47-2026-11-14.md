# UIF-05-47 ループ始点より前の選択から終点を検索

## 原版の観測

O。SfxCowのForward 25,541〜42,921、上段のLoop Lockオフ、Snap To Zeroオンで、Selection 9,496〜15,970を選んだ。赤い選択全体が緑の始点より左にあり、右クリックの **Find Best Loop End From Selection** と **Set Loop From Selection** は有効だった。検索後は緑線と赤帯の位置を保ち、青線が緑線の2 px右へ移った。Start 25,541、End 25,669、Length 129で、Selection Length 6,475と時刻00.215〜00.362はそのまま。短くした範囲を保存できた。[原版のメニュー](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-36-best-menu-before-start.jpg) · [原版の検索結果](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-37-best-before-start-result.jpg)

## macOS Release版の変更と照合

L。修正前は同じ端点でSet Loop From Selectionだけが有効だった。通常の波形面ではループ始点より前の範囲でも検索を許可し、比較する候補がない場合は始点を含む129サンプルのループを設定する。Waveの残りが129サンプル未満ならファイルの末尾までに収める。この短い残量での処理はMac側の境界処理。追加のWave Toolsは既存の有効条件と探索を使う。[修正前のメニュー](../../local/evidence/ui-fidelity/UIF-05-47/before-exact-menu.jpg) · [メニューと処理の入口](../../apps/desktop/src/editors/WaveEditor.cpp) · [候補がない場合の処理](../../modules/formats/src/wave_edit.cpp)

L。UIF-05-46の素材から準備したForward 25,541〜42,921を使った。Retina 2倍、Zoom 1:64の900 ptでは表示開始を5,526サンプルに合わせ、原版画像と同じ波形左端から62→163論理単位のドラッグで選択した。1280 ptではこの位置までスクロールできなかったため、近い範囲をドラッグしてPropertiesのStart・Endを入力し、Returnで確定した。両幅で二つのコマンドの有効表示、25,541〜25,669への変更、赤帯・緑線の同じ画素位置、緑線からRetinaの4 px右に移った青線を照合した。メニューの追加項目と浮動Propertiesの外枠には差が残り、Propertiesの確定値はF11で開いて確認した。[1280 ptの検索メニュー](../../local/evidence/ui-fidelity/UIF-05-47/main-menu.jpg) · [900 ptの検索後](../../local/evidence/ui-fidelity/UIF-05-47/narrow-result-wave.jpg) · [900 ptの確定値](../../local/evidence/ui-fidelity/UIF-05-47/narrow-result-props.jpg)

修正して受入。FileのSaveで両幅のWVPは全バイト一致。独立RIFF照合で `wsmp` のForward 0、Start 25,541、Length 129を確認し、PCM・その他の全チャンク・PROと両SGPは入力と全バイト一致した。別プロセスで同じ値を復元した。原版の保存控えは作業ツリーで確認できず、音声試験は実施していない。ReleaseビルドとCTest 145件は成功。[別起動のProperties](../../local/evidence/ui-fidelity/UIF-05-47/reopen-props.jpg) · [バイトとマーカー座標](../../local/evidence/ui-fidelity/UIF-05-47/verification.json) · [CTest](../../local/evidence/ui-fidelity/UIF-05-47/ctest-release.log)
