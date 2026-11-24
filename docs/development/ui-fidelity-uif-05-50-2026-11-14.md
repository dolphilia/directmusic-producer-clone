# UIF-05-50 WaveのLoop and Release切替と保存

## 原版の観測

O。SfxCowのWaveタブでLoopをオンにし、ForwardからLoop and Releaseへ切り替えると、ラジオの選択だけが移り、Start 25,541、End 42,921、Length 17,381と緑・青の線を保持した。原版の調査記録では、保存したWVPの `smpl` と `wsmp` が同じ範囲のまま種別0から1へ変わり、PCM・形式・GUIDは一致した。原版画像1枚を目視し、WVPの結果は原版調査の記述を参照した。[原版画像](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-44-loop-and-release-selected.jpg) · [保存値の調査](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-editor-loop-options.md#loop-and-release-の保存と単独試聴)

## macOS Release版の変更と照合

L。UIF-05-49で保存したForwardのWVPを試験入力にした。この入力の `smpl` はヘッダーのみ。修正前のReleaseは `wsmp` の種別を1にして保存し、`smpl` のループ数は0だった。単独Waveの方式切替では、切替前の種別と範囲に合う `smpl` のループを更新し、該当するループがなければ追加するようにした。以後の範囲変更と解除にも対応し、独立したループとsampler dataを保持する。回帰試験では、独立した2ループを含むWVP、`smpl` がないWVP、無効なループ数、Undo／Redoを照合した。[Waveの保存処理](../../modules/formats/src/dls_edit.cpp#L60) · [回帰試験](../../tests/wave_edit_tests.cpp#L139)

L。1280 ptではForwardにフォーカスを置き、右矢印でLoop and Releaseへ移動した。900 ptではLoop and Releaseをクリックした。両幅でラジオの排他選択、Start・End・Lengthの維持、緑・青の線と赤いカーソルの保持を確認した。Macのカーソルはクリックで選んだ20,101、原版画像は20,119。Macの波形は浮動Propertiesを閉じて前後を撮り、同じ画像座標で緑線x=1168〜1169、青線x=1710〜1711を検出した。[1280 ptのフォーカス](../../local/evidence/ui-fidelity/UIF-05-50/main-release.jpg) · [900 ptの切替後の波形](../../local/evidence/ui-fidelity/UIF-05-50/narrow-release-wave.jpg)

修正して受入。両幅の保存WVPは全バイト一致した。独立したRIFF照合では、`wsmp` の種別1・Start 25,541・Length 17,381と、`smpl` の種別1・Start 25,541・包含End 42,921を確認した。PCM、形式、GUID、残りのチャンク、PROと両SGPは試験入力と一致した。別プロセスでもLoop and Releaseと両端を復元した。Release CTest 145件成功。[別起動のProperties](../../local/evidence/ui-fidelity/UIF-05-50/reopen-properties.jpg) · [値・バイト・座標の照合](../../local/evidence/ui-fidelity/UIF-05-50/verification.json) · [CTest](../../local/evidence/ui-fidelity/UIF-05-50/ctest-release.log)
