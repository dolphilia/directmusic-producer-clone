# Pattern Part Displayと候補ダイアログの親フォーム

標準ReleaseのAdd New Part Display、Link To Existing Part、Select PartRef to displayは、それぞれの背景・ラベル・ボタンをReskiaで描画し、AppKit窓に提示する。親のスピンは `PropertyFrame`、ボタンは `ClassicButtonPaint` を使う。PChannelの数値とチャンネル名はAppKitフィールドで表示し、候補一覧の行・画面内のスクロールは既存の `NativeFramedChoiceList` が扱う。標準Releaseの3フォームから旧ウィンドウと部品の描画呼び出しを外した。ボタン操作の仲介、候補のモデルおよびTimelineのPart編集・履歴をつなぐJUCEコンポーネントは移行用ホストに残る。[実装](../../apps/desktop/src/editors/Timeline.cpp) · [候補一覧の先行受入](macos-juce-retirement-pattern-part-display-choices-2026-12-01.md)

## 比較候補と素材

先行実行ファイルのSHA-256は `6071c62f1b0e21f85d3a4cfcbfe58f45f149ff4c7b913d007e86b4b16ba678e8`。標準Releaseのarm64 ZIPは `1850f549d726ee354f22e4c12e65185e172d4aff02ee68d2600560ac7886e12e`、新規展開した実行ファイルは `d1048935fe18fac3fe499439f51bb183982280be938a20d826c685caf6414499`、同梱Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。展開後の署名を検証した。共用のボタン・スピンの描画オブジェクトのコンパイル依存にJUCE参照は0件。標準160件、比較構成159件のCTestが通過した。[署名済み候補・SHA-256・コンパイル依存](../../local/juce-retirement-dec01/pattern-part-display-parent-final-candidate/) · [標準CTest](../../local/juce-retirement-dec01/pattern-part-display-parent-final-release-ctest.log) · [比較構成CTest](../../local/juce-retirement-dec01/pattern-part-display-parent-final-compat-ctest.log)

`S4 Integration.pro`（`9fbdf50b599b3c1fc1ae89fdd6bc462fbc787495766036e289cef99a181b642a`）と `Embedded.sgp`（`c7357e51ef503ddf87a02d91e8b89cc9cc846910912abc4232116ac8e741d655`）を作業コピーへ複製した。TreeからEmbeddedを開き、内蔵Pattern Trackを展開し、レーン上端を選択してShift＋Option＋Returnで親を開いた。英語1280 pt・2×で3つの窓はそれぞれ312×163、328×170、328×149 pt。先行と新候補の窓座標・寸法が一致した。[先行の画面とAX](../../local/juce-retirement-dec01/part-display-parent-ref-en2/) · [新候補の画面とAX](../../local/juce-retirement-dec01/part-display-parent-final-en2/)

## 入力、履歴と別起動

最初に未使用のPChannel 2を選択し、数値欄への上下キーとスピン、Tab／Shift＋Tabを確認した。空欄・0・4,294,967,293ではCreate New Partが無効となり、スピンは上限4,294,967,292に留まった。チャンネル名欄では文字入力による値の変化がなかった。AXでは入力を `AXTextField`、チャンネル名を値付きの `AXStaticText` で取得した。[入力とフォーカス](../../local/juce-retirement-dec01/part-display-parent-final-en2/)

PChannel 1でLink To Existing Partを開き、一覧にフォーカスが入ること、Esc後にLinkボタンへ戻ることを確認した。Returnでリンクすると、同じチャンネルに2つの候補が並んだ。表示先の選択はOKにフォーカスが入り、Tab 2回で一覧に移動し、EscでChoose Existing PartRefへ戻った。2行目をクリックしてReturnで確定すると、PChannel 2の数値欄にフォーカスが戻った。Undo／Redo各2回、保存と別プロセスでの候補再表示を英語1280 ptと日本語900 ptの1×／2×で照合した。全条件の保存SGPは各段階で英語2×の先行と全バイト一致した。変更SGPは `b64d8995ad6873ea7876dcdc7edc0fcdd070c66e900ac3f0dd7234d69e064954`。独立RIFF検査では、両RefがPChannel 1の同じPart GUIDを共有し、2番目のRefの表示が1件から2件に増えている。[英語1×](../../local/juce-retirement-dec01/part-display-parent-final-en1/) · [日本語1×](../../local/juce-retirement-dec01/part-display-parent-final-ja1/) · [日本語2×](../../local/juce-retirement-dec01/part-display-parent-final-ja2/) · [RIFFとハッシュ](../../local/juce-retirement-dec01/part-display-parent-riff.json)

## 表示と診断

英語2×でタイトルバーを除いた初期画面の画素差は親7,125／168,480、Link 3,702／186,304、表示先選択4,190／158,752。親では数値の選択・キャレットとテキストの組版、ボタンの輪郭に差がある。名前欄の数字は先行より2×で4 px下に表示された。候補一覧は選択前と選択後の3画像で全画素一致した。[画素の比較](../../local/juce-retirement-dec01/part-display-parent-pixels.txt)

`--snapshot-pattern-part-display-choices` は前面に表示したフォームのAppKit内容を採取する。英語2×で親624×270 px、Link 656×284 px、表示先選択656×242 px。[親](../../local/juce-retirement-dec01/part-display-parent-diagnostic-parent/) · [Link](../../local/juce-retirement-dec01/part-display-parent-diagnostic-link/) · [表示先選択](../../local/juce-retirement-dec01/part-display-parent-diagnostic-display/)

親を開いたまま、およびLinkを開いたまま2×→1×→2×と往復した。フォーム面の倍率変更失敗で、直前のReskiaフレームを保持した記録を両方で採取した。2×に戻した全窓画像の最大RGB差は親12、Link 9だった。初回失敗では親のAppKit状態表示を採取した。子窓の状態表示は、通常の一覧で覆われる位置から、一覧右のボタン帯の下へ移した。[親の初回失敗](../../local/juce-retirement-dec01/part-display-parent-fault-initial-parent/) · [親の倍率往復](../../local/juce-retirement-dec01/part-display-parent-fault-resize-parent/) · [子窓の倍率往復](../../local/juce-retirement-dec01/part-display-parent-fault-resize-chooser/) · [画素比較](../../local/juce-retirement-dec01/part-display-parent-recovery-pixels.txt)

子窓の状態表示を移した候補 `6c25e2f8…` では、Linkの一覧を表示した状態で右側の状態表示を採取し、描画の回復後に通常と同じリンク・表示を保存して別起動した。19件の日英混在名でもホイール、Home／EndとEscを操作し、親へのフォーカス復帰と入力ファイルの全バイト一致を確認した。[子窓の状態表示と復旧](../../local/juce-retirement-dec01/part-display-parent-fault-chooser-visible/) · [19件の一覧](../../local/juce-retirement-dec01/part-display-parent-long-verified-en2/)

入力からボタンへのフォーカス復帰を調整した候補 `f974c91c7d818939162b7b49820f49b2d2e1396972466713ac2fbd65054b22ac`（ZIP `3050cfd87b0331c4f1659dc7ddeb511d04cfeb28fff819a3abd94420965fdd39`）で、PChannel 10の入力とReturnから新規Partを作った。PChannel 11へ進み、先行と同じCreate New Partにフォーカスが戻った。独立RIFF検査では、PChannel 10に固有のPart GUIDを持つ参照と表示が1件ずつ増えた。Undo／Redo、保存と別起動を照合した。標準Releaseの160件と比較構成の159件のCTestが通過した。[署名済み候補](../../local/juce-retirement-dec01/timeline-dialog-parents-final-candidate/) · [作成と履歴](../../local/juce-retirement-dec01/part-display-parent-create-final-en2/) · [RIFF](../../local/juce-retirement-dec01/part-display-parent-create-riff.json) · [標準CTest](../../local/juce-retirement-dec01/timeline-dialog-parents-final-release-ctest.log) · [比較構成CTest](../../local/juce-retirement-dec01/timeline-dialog-parents-final-compat-ctest.log)

## 範囲WAVとCore Audio

保存した両作業コピーを通常の音声デバイスで起動し、0〜6,144 tickを48 kHz・16 bit・ステレオで書き出した。両WAVは192,000フレームで、SHA-256 `bf04ac8c0e183243478bdfdecaa0195b90b5d3b1bcc0c35bd82300534847aceb` が一致した。48 kHzのCore Audio callbackで両方のDLS発音と自然停止を照合した。DLS 384,000フレーム、ピーク0.14131、停止後のピーク0。外部コールバック欠落、締切超過、配送欠落は各0件だった。音響録音・聴取と倍率の異なる物理画面間の移動は全体受入に引き継ぐ。[入力ハッシュ、WAVと実機コールバック](../../local/juce-retirement-dec01/part-display-parent-final-audio/report.json)
