# UIF-01-01 アプリ内のViewメニュー

2026-11-12（日本時間）。アプリ内の `View` を、原版に合わせたチェック列、行間、区切りと右寄せのキー表示に変更した。Releaseで見た目、クリック・キー操作、別起動での復元を確認した。macOSのメニューバーからの実行回数は保留とする。

原版5.3.0.900の実操作（O）では、通常表示のチェックはProject Tree、Standard Toolbar、Status Bar、Transport Controlsの4件。全表示では先頭11項目にチェックが付く。Propertiesは区切りの下にあり、Shift+F11とF11は右列。再起動後の原版にも通常表示の4件が戻る。原版の静止画から判定できる配置とチェックを使い、キー操作はMac Releaseで実測した。[通常表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-20-view-compact.jpg) · [全表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-06-view-full.jpg) · [別起動後](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-28-reopened-view.jpg)

変更前はアプリ内のViewもJUCE標準のポップアップ描画を使っていた。前回の撮影では独立したポップアップが画像に含まれず、変更前の寸法は実測できていない。今回はViewのポップアップを作業領域内に置き、JUCEの項目・選択・入力と既存コマンドを使って専用の寸法で描画した。F11とShift+F11は既存の割り当てから表示する。Macで使うZoom In／OutとTransportはPropertiesの後の区切りの下に置いた。[変更前の記録](ui-fidelity-uif-00-01-2026-11-12.md) · [Viewの描画](../../apps/desktop/src/appearance/ProducerLook.cpp#L242) · [メニューとコマンド](../../apps/desktop/src/Main.cpp#L720)

MacはUIF-00-01の合成Projectを複製し、子窓を最大化してPChannel 10を展開した。macOS 15.6.1、Apple Silicon、Retina 2×で撮影した。ポップアップ左上を原点とし、Macは撮影pxを2で割った。原版は96 DPIのpx。文字とチェックの端は画像の濃い画素から読み取った。[最終ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-01-01/final-release.sha256) · [ソースのSHA-256](../../local/evidence/ui-fidelity/UIF-01-01/final-sources.sha256) · [測定値](../../local/evidence/ui-fidelity/UIF-01-01/final-measurements.json)

| 比較点 | 原版 | Mac 1280 pt／900 pt |
| --- | ---: | ---: |
| ポップアップの幅 | 294 | 294 |
| 先頭2項目の文字上端の間隔 | 22 | 21.5 |
| Standard Toolbarの文字左端 | 39 | 38.5 |
| 同行のチェック左端 | 13 | 13 |
| Shift+F11の文字右端 | 265 | 265.5 |
| Properties上の区切りのy | 249 | 248 |
| ポップアップ全体の高さ | 279 | 352 |

Macの全高にはPropertiesより下の3項目と区切りが含まれる。通常表示では4つのチェックと両方のキー表示を読める。キーボード選択時の青い背景はMac側の描画判断（I）。原版で押下中の色を比較した結果には含めていない。[1280 pt](../../local/evidence/ui-fidelity/UIF-01-01/final-compact.jpg) · [900 pt](../../local/evidence/ui-fidelity/UIF-01-01/final-900-compact.jpg) · [キーボード選択](../../local/evidence/ui-fidelity/UIF-01-01/final-keyboard-highlight.jpg)

- アプリ内のViewでSynth Statusをクリックすると3段になり、開き直すとチェックが付いた。矢印で同じ項目にフォーカスを移してEnterを押すと2段に戻った。選択中にEscを押すとメニューだけが閉じ、Segment1のPChannel 10と表示状態を保持した。F11でSegment1のPropertiesを開閉し、Shift+F11でTreeの表示を往復できた。900 ptでも同じメニューを開き、矢印とEnterで2段と3段を切り替えた。[チェックあり](../../local/evidence/ui-fidelity/UIF-01-01/final-checked-synth.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-01-01/final-accessibility.json)
- 3段の状態で通常終了し、同じReleaseを設定だけ渡して別起動した。Treeで復元されたProjectからSegment1を開くと、3段、Synth Statusのチェック、PChannel 10の展開が戻った。Projectと2本のSegmentは採取前のSHA-256と一致した。最終ReleaseのCTestは144件成功。[別起動後](../../local/evidence/ui-fidelity/UIF-01-01/final-reopened-menu.jpg) · [復元した設定](../../local/evidence/ui-fidelity/UIF-01-01/final.settings) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-01-01/input.sha256) · [CTest](../../local/evidence/ui-fidelity/UIF-01-01/ctest-release.log)
- macOSメニューバーのViewではSynth Statusを含む項目を確認した。項目を選ぶ操作は画面操作ツールで要素IDが無効になり、矢印とEnterでもメニューが閉じなかった。コードではmacOSのメニュー項目が同じコマンドマネージャーを1回呼ぶ経路を確認した。実操作での1回発火と文書の選択保持は、macOSのメニューバーからSynth Statusを1回選べる環境で追試する。[macOSメニューの記録](../../local/evidence/ui-fidelity/UIF-01-01/accessibility.json) · [JUCEの呼び出し経路](../../third_party/JUCE/modules/juce_gui_basics/native/juce_MainMenu_mac.mm#L205)

次は **UIF-01-02**。同じProjectでSegment1とSegment2を開き、アプリ内の `Window` メニューの2文書のチェックと並びを確認するところから始める。[原版の2文書切替](../../legacy/windows/docs/analysis/original-gui/seg-02-03-viewport.md#3-2文書を開いたまま切り替える)
