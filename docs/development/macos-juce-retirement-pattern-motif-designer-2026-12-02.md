# Pattern／Motif Designerの文書面とVariation表

2026-12-02（日本時間）。Piano Roll、Pattern、Part、Note、Variation、Motif Bandページを持つ文書の背景と操作部、Motifのルーラー・Part折畳み時のノート表示、Variation Compatibility表の可視行とセルをReskiaからAppKitへ提示する。数値・名前欄はAppKit入力に接続し、既存の文書ホストがクリック、キー、AX、選択と編集モデルを仲介する。Piano Roll本体とSegment内蔵Patternの専用Variation Choices、コンテキストメニューには旧描画が残る。[文書・フォーム・表](../../apps/desktop/src/editors/StyleEditor.cpp) · [共用ボタン](../../apps/desktop/src/appearance/ProducerLook.cpp) · [Piano Roll](../../apps/desktop/src/editors/PatternRoll.cpp)

従来の浮動子窓ホストを使用すると、先行候補では背面のStyle DesignerのAppKit面が前面のPatternの鍵盤・拍線を覆った。`NativeEditorCanvas` は同じ文書peerで前面にある浮動子窓の矩形を可視領域から除き、子窓の移動・表示・前後切替で再計算する。Style Settings・各ページのAppKit入力も可視領域で切り抜く。描画面と合成を同じ領域で制限し、サーフェスの寸法変更に失敗して直前のフレームを保持した場合も前面へ漏れないようにした。[子窓のクリップ](../../apps/desktop/src/appearance/NativeEditorCanvas.h) · [AppKit提示](../../apps/desktop/src/sequence/SequenceView_mac.mm) · [先行の重なり](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/prior-pages-pattern-en2/expanded-part.png) · [候補の重なり](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/final-pattern-en2/expanded-part.png)

## 候補と素材

先行候補はarm64 `83fbfff09198a1b16b973464deb736aef10ef83bd6d2a7a6f9e78429edeb21a3`。候補は `c08f58446aebaa9160422983275d5b4fb96687418645a4a97ad3b80d42fc4ec3`、ZIPは `9131608795344c18f9334f54b6796e83ec9cdda9a1f2ee910ff74b882a66cb18`。外部ディスク上で標準と互換構成を再ビルドし、CTestは標準160件と互換159件が通過した。標準のZIPを別ディレクトリに展開し、arm64実行ファイル、Reskiaと署名を照合した。[候補のハッシュ](../../local/juce-retirement-dec01/pattern-motif-signed.4G0nxU/sha256) · [標準CTest](../../local/juce-retirement-dec01/pattern-motif-signed.4G0nxU/release-ctest.log) · [互換CTest](../../local/juce-retirement-dec01/pattern-motif-signed.4G0nxU/compat-ctest.log)

比較素材は `Style Designer Study.pro` の `Heartland Study.stp`。STPのSHA-256は `2d1c4368c5be835773bffe3cd9fdb11c01f381c40a8a4c5dbc76a1a68313c685`。Style DesignerからPattern Aとaccordionをそれぞれ開き、Partを展開してページを切り替えた。検証は描画の切替変数を外した通常構成、英語1280 pt、日本語900 ptで実施した。等倍と2倍は同じディスプレイの解像度設定で切り替えた。[操作手順と素材](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/acceptance.py)

## 入力と永続化

PatternとMotifのName欄でEscによる取消し、TabでMeasuresへ移動、Returnで改名を確定した。Patternは続けてVariation 1をDisableにし、どちらの操作もUndo／Redoで保存ファイルを元に戻せることを確認した。先行候補と候補の編集後STPは操作ごとに全バイト一致した。独立RIFF検査では改名の差は各 `pttn/UNFO/UNAM`、Disableの差は `part/prth` のVariation 1の値 `ffffffff` → `00000000` に限られた。別起動で改名・Variationを確認した。[先行の保存STP](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/prior-pages-pattern-en2/) · [候補の保存STP](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/final-pattern-en2/) · [保存・別起動の照合手順](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/compare-pattern.py)

Variation表の1行目でMajor Iをクリックし、表示値を `ffffffff` から `7ffffffe` へ変更した。Undo／Redo、先行とバイト単位で一致する保存STP、スクロールバーによる水平移動とホイールによる垂直移動を確認した。[セル編集](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/final-matrix-en2/matrix-cell.png) · [縦横スクロールのAX](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/final-matrix-en2/matrix-scrolled.ax) · [保存ハッシュ](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/matrix-saved-sha256.txt) · [独立RIFF照合](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/riff.json)

## 表示、重ね順と復旧

英語2×の通常配置で、比較した部品名・値・クリック矩形は一致した。Style Designerの重なりを除いた最大化状態で比較すると、PatternのPiano Rollの鍵盤・拍線とページの選択欄は対象領域で全画素一致し、Variationボタンと入力欄には文字や輪郭の差があった。通常配置ではCtrl＋TabでStyle Designerを前面に移すとTempo欄が表示され、再度Ctrl＋TabでPatternの鍵盤と拍線が表示された。上下に整列すると両方の文書の比較対象が表示された。[通常配置の比較](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/overlapping-pattern-pixels.txt) · [最大化の比較](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/maximised-pattern-pixels.txt) · [子窓切替の画面とAX](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/final-window-order-en2/)

日英1×／2×でPatternとMotifの各ページを確認した。日本語900 ptではPartの下側のInversion Boundary入力とMotifのNote Play Mode入力がスクロール領域で切り抜かれ、範囲外のHigh Inversion BoundaryはAXから外れた。英語で最大化したMotifの展開画面では鍵盤・拍線の比較領域で最大差5階調だった。[英語1×のPattern](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/en1-pattern-pixels.txt) · [日本語2×のPattern](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/ja2-pattern-pixels.txt) · [日本語1×のMotif](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/ja-motif-1x-pixels.txt) · [日本語2×のMotif](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/ja-motif-2x-pixels.txt) · [最大化したMotif](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/maximised-motif-pixels.txt)

診断PNGと実画面は、Motifのページ選択欄と名前欄、PatternのVariation Compatibility表の可視セルで最大RGB差1階調だった。文書面・入力フォーム・Variation表の初回作成失敗と、倍率変更時に直前のフレームを保持することをログで確認した。2×→1×→2×の往復後にページを切り替え、名前とVariationの値を照合した。標準バイナリで旧 `paintMotifTimeline` と `paintVariationCell` がなくなり、互換構成に残ることを確認した。[Motifの診断](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/diagnostic-pixels.txt) · [Variation表の診断](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/diagnostic-matrix-pixels.txt) · [初回作成失敗](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/final-fault-initial-en2/runtime.log) · [倍率変更の復旧](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/final-fault-resize-en2/) · [描画経路](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/binary-routes.txt)

## 音声の回帰

Play From Startで別起動した `Accordion Proof` を試聴した。48 kHzのCore Audio callbackでサンプル61,393フレーム、非無音64,302フレーム、ピーク0.02420076を計測した。自然停止後のピーク、ルーティングと外部コールバックの欠落、レンダー期限超過は各0だった。音響録音・聴取と物理ディスプレイ間の移動は統合試験に引き継ぐ。[別起動のCore Audio](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/reopened-motif-en2/motif-core-audio.json)

S4の外部Styleと内蔵Patternを0〜6,144 tick、48 kHz・192,000フレームで書き出し、どちらも先行の範囲WAVと全バイト一致した。共用フォームを使うChordMapのMap Detailsと、Wave文書の編集・保存を再試験した。[S4の範囲WAV](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/audio/report.json) · [ChordMap](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/chordmap-regression.log) · [Wave](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/wave-regression.log)

## 次の比較基準

Piano Roll本体に既存描画が残る候補 `c08f5844…` で、Pattern AのPart展開後に空のグリッドをダブルクリックし、音符の挿入・Undo／Redoと保存STPを採取した。同じ鍵盤・拍線・ノートを描くMotifとSegment内蔵Patternの横Timelineに加え、内蔵Patternの専用Variation Choicesを引き継ぐ。[音符挿入の先行基準](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/retained-roll-note-baseline-en2/) · [基準STPのハッシュ](../../local/juce-retirement-dec01/pattern-motif-designer-proof.96M9AF/roll-note-baseline-sha256.txt) · [保管台帳](../../local/external-storage/juce-retirement-pattern-motif-2026-12-02.tsv)

## 2026-12-06の独立PatternとMotifの操作ボタン

編集と試聴のボタン、チェック欄、Partの折畳みを独立AppKit文書枠の入力へ接続した。英語2×でPattern名とVariationの無効化を操作し、Undo／Redo後のSTPは共有方式と一致した。音符を追加してNote MembershipのVariation 1を変え、Undoで音符追加直後のSTPに戻り、Redoのファイルは先行と全バイト一致した。日本語1×でMotifの初回描画から復旧した。[比較と保存値](../../local/juce-retirement-dec01/appkit-native-pattern-buttons-proof.Jn9eeB/button-comparison.log) · [日本語の復旧](../../local/juce-retirement-dec01/appkit-native-pattern-buttons-proof.Jn9eeB/motif-narrow-ja1/)

Motif `accordion` の試聴をボタンから開始し、48 kHzのCore Audioで非無音出力を確認した。Stop後のピークは0で、ルーティング欠落、外部コールバック欠落と期限超過は各0件だった。操作後のSTPを全バイト保持し、S4外部Styleと内蔵Patternの範囲WAVも先行と全バイト一致した。[試聴と停止](../../local/juce-retirement-dec01/appkit-native-pattern-buttons-proof.Jn9eeB/native-motif-audition-verified-en2/audition.json) · [S4範囲WAV](../../local/juce-retirement-dec01/appkit-native-pattern-buttons-proof.Jn9eeB/audio/report.json)

署名済みarm64実行ファイルは `0522bc7f7f021c0f21605a7048211f847b1371a209ef49ca84f0cdb722e8a0b1`、ZIPは `8c6b2c335d0c1d399d399e432725530ae006be250868b3cd0acdc2fe7e5d793f`。標準160件・比較159件のCTestが通過した。描画専用143オブジェクトのJUCEヘッダー参照とアプリ74オブジェクトの旧部品直接生成参照は各0件。リンクに `juce_graphics` 18件と `juce_gui_basics` 5件が残る。文書の選択欄とフォーム、ロール上部のVariationボタン、埋め込みpeerを続ける。[候補と監査](../../local/juce-retirement-dec01/appkit-native-pattern-buttons-signed.BLaEMk/) · [保管台帳](../../local/external-storage/juce-retirement-native-pattern-buttons-2026-12-06.tsv)

## 2026-12-06のPatternとMotifの直接AppKit表示

候補 `11998a5f…` で選択欄、フォーム、Variationの単独選択と文書内のキー順をAppKitへつなぎ、独立Pattern／Motif文書の埋め込みpeerを外した。英語2×でPattern名からMeasuresへのTab、Esc・Return、Variation表のMajor I・保存・別起動、Variationボタンの単独選択、日本語1×で狭幅と初回復旧を確認した。独立文書の `activeDocumentHasPeer` は `false`。共有方式の編集も照合した。[独立文書と画素](../../local/juce-retirement-dec01/appkit-direct-pattern-motif-proof.iZQYcr/direct-pattern-comparison.log) · [フォームと履歴](../../local/juce-retirement-dec01/appkit-direct-pattern-motif-proof.iZQYcr/pattern-direct-en2/) · [Variation表](../../local/juce-retirement-dec01/appkit-direct-pattern-motif-proof.iZQYcr/direct-matrix-en2/)

ピアノロールの音符追加・ドラッグ・Escと履歴を照合し、先行と同じ保存を別起動で確認した。選んだ5状態のピアノロール各403,200画素は先行と一致した。メニューの診断PNGを採取し、クリックで音符を挿入した。Motifの試聴ボタンは48 kHzで非無音を出し、Stop後はピークと欠落数が0だった。S4の外部Styleと内蔵Patternの範囲WAVは先行と全バイト一致した。[保存値と画素](../../local/juce-retirement-dec01/appkit-direct-pattern-motif-proof.iZQYcr/direct-pattern-comparison.log) · [右クリックの診断](../../local/juce-retirement-dec01/appkit-direct-pattern-motif-proof.iZQYcr/menu-direct-en2/native-menu.png) · [試聴](../../local/juce-retirement-dec01/appkit-direct-pattern-motif-proof.iZQYcr/motif-direct-en2/audition.json) · [S4範囲WAV](../../local/juce-retirement-dec01/appkit-direct-pattern-motif-proof.iZQYcr/audio/report.json)

署名済み実行ファイルは `11998a5f3be550686b238b62f3dfe68875857e9060a0d33133ff01962b7f172c`、ZIPは `6ddc0affdec7f33c6194a45ead5b3a5ed698b74a7bf2c7bd7ff640d725ccdc41`。標準160件・比較159件のCTestが通過した。描画専用143オブジェクトのJUCEヘッダー参照とアプリ74オブジェクトの旧部品直接生成参照は各0件。リンクには `juce_graphics` 18件と `juce_gui_basics` 5件が残る。Segment内蔵Patternの専用Variation Choicesは入力と埋め込みpeerの移行を続ける。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-direct-pattern-motif-signed.Io8fMT/)

日本語1×のMotifでも埋め込みpeer不在と初回復旧を確認し、英語のMotifを改名して別起動で読み戻した。候補268ファイルと検証資料578ファイルをCT2000X8へ保管し、全ファイルのハッシュと署名を照合した。[日本語のMotif](../../local/juce-retirement-dec01/appkit-direct-pattern-motif-proof.iZQYcr/motif-direct-ja1/) · [編集と別起動](../../local/juce-retirement-dec01/appkit-direct-pattern-motif-proof.iZQYcr/direct-motif-reopen-en2/) · [保管台帳](../../local/external-storage/juce-retirement-direct-pattern-motif-2026-12-06.tsv)
