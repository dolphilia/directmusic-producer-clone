# UIF-05-40 Wave試聴後のProject閉鎖とView

## 原版の観測

O。DirectMusic Producer 5.3.0.900ではProjectを閉じた後も同じProducerが1件残る。1280×752 pxの終了画面に子窓とPropertiesはなく、左のTreeは白い空欄、作業領域は灰色。ViewではProject Tree、Standard Toolbar、Status Bar、Transport Controlsだけにチェックが付いている。標準とTransportの2段が並び、Primaryとテンポは空欄、倍率はx100%。Status Barには `For Help, press F1` が表示されている。再生と録音のアイコンには色が残る。閉鎖後にそれらを押した結果は原版資料では未観測。[終了時のView](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-116-actual-final-view.jpg) · [空の作業領域](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-117-actual-final-workspace.jpg) · [原版の終了記録](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-document-loop.md#終了時の状態と追試)

## macOS Release版との照合

L。macOS 15.6.1、Retina 2倍。UIF-05-39の保存物を2組複製し、Bundle IDと表示設定を検証用に分離した。実行ファイルは既存ReleaseとSHA-256が一致する。1280／900 ptで、収録ツールバーを表示した状態からTreeのWaveを開き、Play From Startで単独試聴し、Stop Immediatelyで止めた。48 kHzのCore Audio callbackでWaveフレームの生成を確認し、ストリーム欠落は0件。Viewから収録段を隠し、SfxCowのSegmentを前面にしてFileの `Close Project FarmGameProject` を実行した。900 ptではWave項目の浮動Propertiesを開いてから本体にフォーカスを戻し、アプリ内Fileを使った。両幅とも保存確認なしで閉じた。[1280 ptの試聴](../../local/evidence/ui-fidelity/UIF-05-40/main-wave-playing.jpg) · [900 ptの閉鎖前](../../local/evidence/ui-fidelity/UIF-05-40/narrow-before-close.jpg) · [900 ptの浮動Properties](../../local/evidence/ui-fidelity/UIF-05-40/narrow-sheet-position.jpg)

L。同じPIDで子窓、Treeの全行、浮動Properties、Primaryとテンポの表示が消え、白いTreeと灰色の作業領域が残った。Windowに文書の項目はなく、F11でもシートは開かない。Viewのチェックは両幅で原版と同じ4項目。倍率はx100%で、再生・録音は対象がないため無効。MacにはBeat／Bar／PanicとView末尾のZoom In／Zoom Out／Transportがあり、閉鎖直後のStatus Barは空欄。操作ヒントを表示する領域は残る。JPEGの中央採色では作業領域のRGB各成分が原版171、Mac158だった。Macのアプリ枠・撮影経路を含む画像上の差として記録した。[1280 ptのView](../../local/evidence/ui-fidelity/UIF-05-40/main-view.jpg) · [1280 ptの作業領域](../../local/evidence/ui-fidelity/UIF-05-40/main-empty.jpg) · [900 ptのView](../../local/evidence/ui-fidelity/UIF-05-40/narrow-view.jpg) · [900 ptの作業領域](../../local/evidence/ui-fidelity/UIF-05-40/narrow-empty.jpg)

標準4項目とProject閉鎖後の表示を既存実装で受入。両幅のPRO・WVP・両SGPは操作前と全バイト一致し、Release CTestは145件すべて成功した。この試験ではWAV収録と音響録音・聴取は行っていない。SEG-14のWave文書と項目継承の掲載31枚を目視し終えた。次のケースでは別資料のWave Properties初期状態とSnap To Zeroを照合する。[画面・PID・保存物の検証](../../local/evidence/ui-fidelity/UIF-05-40/verification.json) · [SHA-256の照合](../../local/evidence/ui-fidelity/UIF-05-40/input-check.log) · [CTest](../../local/evidence/ui-fidelity/UIF-05-40/ctest-release.log)
