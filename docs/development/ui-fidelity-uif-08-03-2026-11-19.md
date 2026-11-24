# UIF-08-03　StylePlayerの候補順・スクロール・Escape

macOS Releaseの1280／900 ptで、StyleとChordMapの名前順、Shapeの9候補、Style一覧のスクロール、Escapeから元の欄への復帰を修正受入した。両幅で停止中のExternalへ戻り、各97ファイルの内容と更新時刻を保持した。StylePlayerの原版実機図は今回の3点を含めて累計7/54点を目視した。[照合結果](../../local/evidence/ui-fidelity/UIF-08-03/verification.json)

## 原版資料と比較Project

O。図03のStyle一覧は選択中のRock Iの周辺を表示し、Rock II、Rock IIIが続く。右端に縦スクロールバーがある。図05ではBoogieからtensionまでのChordMap 27件が一つの一覧に収まる。図09はFalling、Level、Loopable、Loud、Peaking、Quiet、Random、Rising、Songの順。本文に、矢印をクリックして開き、値を変えずにEscapeを押すと一覧が閉じたとある。3図と本文を調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` のSHA-256と照合した。[原版の選択リスト](../../legacy/windows/docs/analysis/original-gui/ui-14-styleplayer-live.md#選択リストと-style-の切替) · [3図の一覧](../../local/evidence/ui-fidelity/UIF-08-03/reference/overview.png)

L・D。UIF-08-02のS4を幅別に複製し、合成のStyle 64件とChordMap 26件を降順で追加した。元のRelative StyleとChordmap1を含めてStyle 65件とChordMap 27件。追加素材はそれぞれのS4素材から文書名と文書GUIDを変えた複製で、Projectには一意のファイルIDと相対参照を登録した。原版の配布素材と一覧の全名称は直接照合を保留した。[S4の来歴](ui-fidelity-uif-08-02-2026-11-19.md#原版の4図と素材) · [比較Projectの作成](../../local/evidence/ui-fidelity/UIF-08-03/setup.py)

## 候補順とスクロール

L・I。基準版はProjectの登録順を使い、StyleのRelative Styleの次がQA Style 64、ChordMapのChordmap1の次がQA Map 26だった。Shapeは実装上QuietがPeakingの前だった。MacではStyleとChordMapの候補を、大小文字を区別せず数値も考慮する名前順にした。Styleの初期参照は並べ替え前に決め、保存済み参照は文書IDで解決する。Shapeは原版の表示順にして、項目IDを既存の列挙値に明示的に対応づけた。[基準版のStyle選択](../../local/evidence/ui-fidelity/UIF-08-03/wide-baseline-style-first-next.txt) · [基準版のChordMap選択](../../local/evidence/ui-fidelity/UIF-08-03/wide-baseline-map-second-next.txt) · [文書候補の実装](../../apps/desktop/src/Main.cpp#L7852) · [Shapeの実装](../../apps/desktop/src/editors/StylePlayerDialog.cpp#L61)

L。両幅でStyleの長いポップアップを開き、キー操作でQA Style 1とQA Style 64を選べた。別起動でStyleの矢印をクリックし、スクロール前は一覧内の同じ座標でRelative Styleを、上へのスクロール後はQA Style 22を選べた。ChordMapはMacのNoneに続く27件がChordmap1、QA Map 1〜26の順で、Shapeは原版と同じ9件を候補から順に選べた。Macのポップアップはダイアログと別に描画され、取得した画面とAXツリーに一覧本体が含まれないため、候補順とスクロールは選択結果で照合した。原版のスクロールバーと、ChordMap全件が同時に見えるときの寸法・配置は保留。[1280 ptで選択した順](../../local/evidence/ui-fidelity/UIF-08-03/wide-order.json) · [900 ptで選択した順](../../local/evidence/ui-fidelity/UIF-08-03/narrow-order.json) · [1280 ptのスクロール後](../../local/evidence/ui-fidelity/UIF-08-03/wide-wheel-after.txt) · [900 ptのスクロール後](../../local/evidence/ui-fidelity/UIF-08-03/narrow-wheel-after.txt)

## Escape、編集対象、保存物

L。選択を動かさずEscapeを1回押すと、両幅で一覧のみ閉じ、Relative Style、None、Songと他の初期値を保持した。AXで元の欄へのフォーカスを確認し、TabはそれぞれChordMap、Band、Harmonic Activityへ進んだ。マウスでStyle一覧をスクロールしてからEscapeした場合も、Relative StyleとStyle欄のフォーカスを保持した。Cancelでダイアログを閉じた前後の本体AXは各幅で一致し、編集対象はExternal、Transportは停止中の先頭だった。[900 ptのStyle復帰](../../local/evidence/ui-fidelity/UIF-08-03/narrow-style-escape.txt) · [900 ptのChordMap復帰](../../local/evidence/ui-fidelity/UIF-08-03/narrow-map-escape.txt) · [900 ptのShape復帰](../../local/evidence/ui-fidelity/UIF-08-03/narrow-shape-escape.txt) · [スクロールからの復帰](../../local/evidence/ui-fidelity/UIF-08-03/narrow-wheel-escape.txt) · [本体に戻った状態](../../local/evidence/ui-fidelity/UIF-08-03/narrow-closed.txt)

L。保存済みRelative Style ArrangementのRecomposeに、Rising、Chordmap1、Seed 321、Variation 2、Intro／Endオフが戻った。両幅の通常操作と別起動のスクロール操作で48 kHz／256 framesのCore Audio callbackが進み、Transport起動と非ゼロ出力は0だった。各97ファイルのSHA-256と更新時刻が起動前後で一致した。Debug／Releaseの構成済みCMakeビルドに成功し、CTestは各147件成功。音響録音・聴取は保留。[保存済みRecipe](../../local/evidence/ui-fidelity/UIF-08-03/narrow-recipe.txt) · [証拠の照合コード](../../local/evidence/ui-fidelity/UIF-08-03/verify.py) · [Debug CTest](../../local/evidence/ui-fidelity/UIF-08-03/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-03/ctest-release.log)

次はStyle確定後のBand／Motifの候補更新と他の入力値の保持を図07・45・46から照合する。原版でキー移動中に候補と試聴が切り替わる経路は後続に引き継ぐ。[計画書](../plans/macos-original-gui-refinement-plan.md)
