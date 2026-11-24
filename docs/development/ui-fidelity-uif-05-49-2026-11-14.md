# UIF-05-49 WaveのEnd入力とTab確定

## 原版の観測

O。上段のEndをHome→Shift+Endで全桁選択し、42,921を入力した。入力中はEndの文字列だけが変わり、青線とLengthは直前の確定値を保った。TabでLengthへ移ると青線とLengthが更新され、Start 25,541とSelection 9,496〜15,970を保った。入力中の原版画像のLengthは38,327。直前の試行でEndをWave末尾の63,867に確定しており、画像の青線もその位置にある。Tab後のLengthは17,381。[原版の入力中](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-40-end-field-selected.jpg) · [原版の確定後](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-41-end-committed.jpg) · [原版の手順](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-editor-loop-options.md#loop-and-release-の保存と単独試聴)

## macOS Release版の変更と照合

L。修正前はEnd欄からTabで離れてもLength 129と青線は旧値のままだった。単独WaveのEnd欄で、変更された値をフォーカス離脱時に既存の確定処理へ渡すようにした。Escは確定済みの値を戻し、既存のReturnとスピンも同じ確定処理を使う。[修正前のTab直後](../../local/evidence/ui-fidelity/UIF-05-49/before-tab.jpg) · [End欄の実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

L。前ケースで保存した短いForwardのWVPを使用した。開始時はStart 25,541、End 25,669、Length 129。原版と同じ選択値を用意し、1280／900 ptでEnd欄をHome→Shift+Endで置換した。試験では37,000をEscで取消し、42,921を入力し直した。両幅で入力中のLength 129、Tab後のLength 17,381、Lengthへのフォーカス移動、確定後の青線の移動、緑線とSelection 9,496〜15,970の保持を確認した。Macの採取画像では入力中の浮動Propertiesと確定後の波形を別々に記録したため、入力中の青線は修正前の波形と確定前の数値から照合した。[1280 ptの入力中](../../local/evidence/ui-fidelity/UIF-05-49/main-typed.jpg) · [900 ptのTab直後](../../local/evidence/ui-fidelity/UIF-05-49/narrow-committed.jpg) · [900 ptの青線](../../local/evidence/ui-fidelity/UIF-05-49/narrow-wave.jpg)

修正して受入。両幅で保存したWVPは全バイト一致し、別起動でForward 25,541〜42,921を復元した。独立RIFF照合では `wsmp` のループ長だけが変わり、PCM、その他のチャンク、PROと両SGPは入力と一致した。Release CTest 145件成功。音声試験は実施していない。[別起動のProperties](../../local/evidence/ui-fidelity/UIF-05-49/reopen-properties.jpg) · [値・バイト・マーカー照合](../../local/evidence/ui-fidelity/UIF-05-49/verification.json) · [CTest](../../local/evidence/ui-fidelity/UIF-05-49/ctest-release.log)
