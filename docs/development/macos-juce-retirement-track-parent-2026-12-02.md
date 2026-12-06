# Add New Tracksの親フォーム

## 描画と候補

標準ReleaseのAdd New Tracksは、既存の一覧用Reskia面に背景とOK／Cancelを描く。`ClassicButtonPaint` が有効・無効、押下、既定ボタン、フォーカスの点線を描き、AppKitがウィンドウとタイトルバーを持つ。従来のListBox・ボタンは入力とAX、ダイアログは選択の確定・取消しを仲介する。標準ReleaseはJUCEの窓背景とボタン描画をこの入口で呼ばない。旧窓とボタンの描画は比較構成に残す。共用する `ChoiceListPaint` と `ClassicButtonPaint` のコンパイル依存と未定義シンボルにJUCE参照は0件だった。[フォーム](../../apps/desktop/src/editors/SegmentCreation.cpp) · [ボタン描画](../../apps/desktop/src/appearance/ClassicButtonPaint.cpp) · [一覧の先行受入](macos-juce-retirement-track-choices-2026-11-30.md) · [描画のコンパイル依存](../../local/juce-retirement-dec01/track-parent-final-candidate/paint-deps.log) · [未定義シンボル](../../local/juce-retirement-dec01/track-parent-paint-undefined.txt)

先行候補の実行ファイルは `244394a0d3bfb95f17d6eed8cca28d452cf6d2ecb68989165402fe23ba553b8c`。標準Releaseのad hoc署名済みarm64 ZIPは `a5d1d327f7d8dbba19c7ac45cd8f6a3b458a41e3dbce614f6eb442812f021803`、新規展開した実行ファイルは `c92c15f9f6642614aa7816a1cb4fb684e952e7cdc17f33479c62d3f469ed8cc0`、Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。展開後に署名を確認した。CTestは標準160件と比較構成159件が通過した。[候補・ハッシュ](../../local/juce-retirement-dec01/track-parent-final-candidate/) · [標準CTest](../../local/juce-retirement-dec01/track-parent-final-release-ctest.log) · [比較構成CTest](../../local/juce-retirement-dec01/track-parent-final-compat-ctest.log)

UIF-07-01の素材の作業コピーを使った。`Project2.pro` は `873610bd2142c54799a8091c1280c5160813966f3d82e42d3bde91ccc7034d09`、`Segment1.sgp` は `be3c48c29a043cc543223753883bddd99d9ae33ad85b20d73511d80c03cb8468`、`Segment2.sgp` は `45490cfd4bcb677a4efafc65e85ccec47e4414af90dae0118a5406a1a5c6727a`。Treeから `Segment1.sgp` を開き、Command＋Shift＋Tで17行とBandの初期選択を表示する。[素材の来歴](ui-fidelity-uif-07-01-2026-11-16.md) · [先行候補の親フォーム](../../local/juce-retirement-dec01/add-new-tracks-parent-baseline-en2/)

## 選択、取消しと保存

英語・日本語の2×でGrooveをクリックし、Shift＋↓でMuteまでの4行を範囲選択した。Shift＋↑で範囲を縮め、Shift＋↓で復元した。TabでOK、次のTabでCancelへ進み、Shift＋TabでOKに戻った。Escと、Cancelにフォーカスした状態でのReturnの両方で閉じ、素材一式のハッシュを保持した。一覧からのReturnで確定するとGroove、Lyric、Marker、Muteの4トラックが追加された。Undo／Redoして保存し、別プロセスで4トラックを確認した。日本語900 ptでは下へスクロールしてMarkerまで照合した。先行の英語保存と最終候補の日英の保存SGPが全バイト一致し、SHA-256は `76586a34aeab83a394c28ad39899743ebb7219f45a46d5901a77dd002f2e2f12`。Undo後は入力と一致した。[英語の先行候補](../../local/juce-retirement-dec01/track-parent-old-en2/) · [英語の標準候補](../../local/juce-retirement-dec01/track-parent-final-en2/) · [日本語の標準候補](../../local/juce-retirement-dec01/track-parent-final-ja2/)

別のRIFF検査で既存6トラックと他のチャンクの一致を確認し、末尾にGroup 1の空トラック4件を確認した。[保存値の独立検査](../../local/juce-retirement-dec01/track-parent-riff.json)

## 表示と復旧

日英の1×／2×で初期、OKフォーカス、Cancelフォーカスを照合した。窓は310×294 ptで各条件の座標が一致した。2×では一覧の172,200画素、1×では43,050画素がすべて一致した。英語2×の初期画像全体は364,560画素のうち5,354画素、ボタン領域は16,896画素のうち510画素が変わった。日本語2×のボタン領域は同じ面積で763画素が変わった。通常画像で文字の輪郭、既定枠、フォーカス点線、ボタンの位置を照合した。英語2×の診断PNGは620×532 px、SHA-256は `024d6e7ead6124ebf51af266deb05ee1d67ab182a579b866ae2d3ab8a25b3b7e`。通常画像の内容のみとの画素差は5,709／329,840だった。[日英の画素計測](../../local/juce-retirement-dec01/track-parent-layout.txt) · [診断PNGと通常画像](../../local/juce-retirement-dec01/track-parent-final-diagnostic/)

初回サーフェスの失敗ではAppKitの状態表示を採取し、復旧後に範囲選択、確定・取消し、保存と別起動を確認した。2×→1×→2×の失敗注入では直前のReskiaフレームを保持し、2×復帰後のAX出力が一致した。窓内容の画素差は644／329,840、最大差は7だった。ルーラーのコンテキストメニューから開いてCancelで戻る入口と、新規SegmentのLengthから初回のトラック追加へ進みSequence Trackを確定する入口も確認した。先行の通常ログでは `Dialog buttons` が記録され、標準候補の通常ログでは0件だった。[初回の状態表示と復旧](../../local/juce-retirement-dec01/track-parent-final-initial/) · [倍率変更と復旧](../../local/juce-retirement-dec01/track-parent-final-resize/) · [ルーラーと新規Segment](../../local/juce-retirement-dec01/track-parent-final-entries/)

Command＋クリックでBandの初期選択を解除したときに、両候補のOKが無効になった。Grooveを選び直し、OKを押して枠外へドラッグしてから離した。押下中の表示と取消し後の素材の一致を照合した。[標準候補の無効・押下](../../local/juce-retirement-dec01/track-parent-button-states-standard/) · [先行候補の無効・押下](../../local/juce-retirement-dec01/track-parent-button-states-reference/)

## 音声の照合

0〜6,144 tickの編集前・編集後を先行と標準で書き出した。非無音の48 kHzステレオWAVは4本とも194,283フレーム、SHA-256は `8d6f3d06558f580a7ddbc349f476655a3fb1948e26d9ced5eedf90ba2f8b73b5` だった。編集後の別起動ではMacBook Proのスピーカー出力を48 kHzで開き、両候補のCore Audio callbackで信号、再演奏、2回のStopのピーク0を確認した。音響録音・聴取と物理ディスプレイ間の移動は全体の受入へ引き継ぐ。[WAVとCore Audioの照合結果](../../local/juce-retirement-dec01/track-parent-audio/summary.json)

## 次のSequence Controllerの比較基準

同じ候補で `Windows Focus Baseline.pro` の `EditPosition.sgp` を開き、PChannel 1のCC欄からAdd New CC Trackを表示した。英語2×の親フォームは382×146 pt。初期値 `PBend - create` からRPNを選び、0で `Pitch Bend Range`、16384で説明とOKの無効を確認した。Cancelの前後で素材のハッシュが一致した。[初期・RPN・無効と取消し](../../local/juce-retirement-dec01/sequence-controller-parent-baseline-en2/)
