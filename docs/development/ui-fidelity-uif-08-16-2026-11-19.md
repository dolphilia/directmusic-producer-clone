# UIF-08-16　StylePlayerのメニューとAbout

macOS Releaseの1280／900 ptで、StylePlayer内のメニューから専用Aboutを開き、ポインターとキーで閉じて入力や編集へ戻る操作を修正して受入。原版のStylePlayer実機図は累計52/54点を目視した。[照合結果](../../local/evidence/ui-fidelity/UIF-08-16/verification.json)

## 原版資料と比較条件

O。図49ではAlt+Spaceで開くシステムメニューに移動、閉じる、About StylePlayerが並ぶ。図50のAboutにはStylePlayer Version 1.0とMicrosoftの著作権表記、OKがある。図49は235×81 px、図50は355×116 px、96 DPI。図と本文のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` の内容と一致した。[原版のAboutと操作](../../legacy/windows/docs/analysis/original-gui/ui-14-styleplayer-live.md#about移動終了素材なしの起動) · [2図の一覧](../../local/evidence/ui-fidelity/UIF-08-16/reference/overview.png)

L・D。UIF-08-15の32小節の比較Projectを複製し、C Signal／Harmony Signal、Rising、Intro／Endオフ、保存済みSeed 654を使った。macOS 15.6.1、Retina 2×。1280 ptはTree、900 ptはファイル選択から同名のSegmentを開いた。本体の画像は2560×1656／1800×1656 px、StylePlayerは1140×1142 px。Aboutは手前に開き、採取画像は背面を含む700×300 pxだった。[比較素材と設定](../../local/evidence/ui-fidelity/UIF-08-16/setup.py) · [900 ptの画面比較](../../local/evidence/ui-fidelity/UIF-08-16/narrow-comparison.jpg)

## メニュー、About、入力への復帰

I・L。基準版のStylePlayer内には専用メニューがなかった。下部にStylePlayer Menuを追加し、既存のMac版コンテキストメニューと同じShift+F10からも開けるようにした。Close StylePlayerはCancelと同じ経路を使い、About StylePlayerは親ダイアログに関連付けた別のメッセージを開く。表示はStylePlayer Version 0.1.0で、両幅の `CFBundleShortVersionString` と一致した。メニューの取り消しとAboutの閉鎖後は入力に使っていた部品にフォーカスを戻す。入力中の欄でもShift+F10を受け取るよう接続した。[変更前のStylePlayer](../../local/evidence/ui-fidelity/UIF-08-16/wide-baseline-initial.jpg) · [メニューとAboutの実装](../../apps/desktop/src/editors/StylePlayerDialog.cpp#L205) · [AboutのAX](../../local/evidence/ui-fidelity/UIF-08-16/narrow-pointer-about.txt)

L。両幅でSeedに2026を入力し、メニューのクリックからAboutを開き、OKで閉じた。Shift+F10でメニューを開いてEscapeで取り消すと、Seed欄を選び直さず2027へ入力を続けられた。続いて試聴中にShift+F10、矢印、ReturnでAboutを開き、Returnで閉じて2028まで入力を続けた。AboutでEscapeを押した場合もStylePlayerへ戻り、設定を保持した。試聴番号1はAboutの前後で継続し、Core Audio callbackのDLS発音フレームも増えた。900 ptの最初のAboutは経過3.355秒、Return直後は3.755秒だった。[クリックで開いたメニュー](../../local/evidence/ui-fidelity/UIF-08-16/narrow-pointer-menu.jpg) · [キーで開いたメニュー](../../local/evidence/ui-fidelity/UIF-08-16/narrow-keyboard-menu.txt) · [入力を続けた状態](../../local/evidence/ui-fidelity/UIF-08-16/narrow-live-draft-resumed.txt) · [試聴の計測](../../local/evidence/ui-fidelity/UIF-08-16/verification.json)

L。メニューのClose StylePlayerで試聴が停止し、元のRelative Style Arrangementに戻った。Primary、編集カーソル、横スクロールを保持した。開き直すとSeedは保存済みの654、進捗は0だった。両幅で通常終了後の各8ファイルのSHA-256と更新時刻が一致した。Debug／Releaseの構成、ビルド、CTest各147件が成功した。[メニューから閉じた後](../../local/evidence/ui-fidelity/UIF-08-16/narrow-menu-closed-form.jpg) · [再度開いたSeed](../../local/evidence/ui-fidelity/UIF-08-16/narrow-form-reopened.txt) · [照合コード](../../local/evidence/ui-fidelity/UIF-08-16/verify.py) · [Debug CTest](../../local/evidence/ui-fidelity/UIF-08-16/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-16/ctest-release.log)

## 残差と次のケース

MacではStylePlayerダイアログ内にメニューを置いた。原版のウィンドウ枠のメニュー、Alt+Space、移動コマンドと外観は残差。今回は画面、保存物、Core Audio callbackを確認し、音響録音・聴取は保留。次は図88・89で、ウィンドウの移動と右端をドラッグしたときの寸法、閉じた後の編集への復帰を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md)
