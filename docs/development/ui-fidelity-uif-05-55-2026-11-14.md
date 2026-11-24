# UIF-05-55 Waveの保存前後の選択・Lock・Snap To Zero

## 原版の観測

O。SfxCowのLoop and Releaseを選んだまま、上下のLockをオンにして保存した。ループは25,541〜42,921、Length 17,381。Selectionは47,098〜49,997、Length 2,900で、対応する赤い帯が残り、上下のLength欄は灰色。Status Barの選択時刻は01.070〜01.136。右クリックメニューのSnap To Zeroにチェックはなかった。原版の調査記録では、これらの画面状態を変更する前後のWVPはハッシュが一致した。画像2枚を目視し、WVPの比較結果は調査記録を参照した。[原版の保存時](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-55-editor-options-save.jpg) · [原版のWaveメニュー](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-56-pre-close-menu-snap-off.jpg) · [操作と保存値の調査](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-editor-loop-options.md#保存で復元される値とエディターの状態)

## macOS Release版の照合

L。UIF-05-50で保存したWVPを1280／900 ptの別プロセスで開いた。波形にフォーカスしてShift+F10でSnap To Zeroをオフにし、PropertiesのSelection Start・Endに47,098と49,997を入力してから上下のLockをオンにした。900 ptではZoom 1:64を保ち、水平スクロールで選択の両端を表示した。1280 ptはツールバーのSave File、900 ptは浮動Propertiesを開いたまま⌘Sで保存した。[1280 ptの保存前Properties](../../local/evidence/ui-fidelity/UIF-05-55/main-before-props.jpg) · [900 ptの保存後Properties](../../local/evidence/ui-fidelity/UIF-05-55/narrow-after-props.jpg)

L。両幅で保存前後のLoop and Release、ループと選択の数値、2つのLockのチェック、灰色のLength欄と無効のスピンを確認した。緑・青のループ線と赤い選択帯は各幅で同じ座標にあり、Status Barの時刻も原版と一致した。Snap To Zeroは保存前後ともチェックなし。MacのメニューはShift+F10で開き、原版画像では右クリック位置に開いている。[1280 ptの保存後の波形](../../local/evidence/ui-fidelity/UIF-05-55/main-after-wave.jpg) · [900 ptの保存後のメニュー](../../local/evidence/ui-fidelity/UIF-05-55/narrow-after-menu.jpg)

現行実装で受入。両幅で保存時にWVPが置き換わったことをinodeで確認し、保存後のWVP・PRO・両SGPは入力と全バイト一致した。RIFFの `wsmp` と `smpl` は種別1と同じ範囲を保持。Release CTest 145件成功。Projectを閉じる際のWave保存確認と、再読込後のエディター状態は次のケースで照合する。[画像座標と保存値の検証](../../local/evidence/ui-fidelity/UIF-05-55/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-55/ctest-release.log)
