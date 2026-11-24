# UIF-08-04　Style確定後のBandとMotifの候補

macOS Releaseの1280／900 ptで、Styleを確定したときのBand候補と、Motifがない場合の無効表示を修正受入した。Band数9→1、Motif数4→0の切替と復帰、手動入力と停止状態の保持を照合した。原版のStylePlayer実機図は今回の3点を含め累計10/54点を目視した。[照合結果](../../local/evidence/ui-fidelity/UIF-08-04/verification.json)

## 原版資料と比較Project

O。図07ではRock IのBandがAppalachianからSynthまで名前順に9件並び、2行目のDefaultが選択されている。図45のRumbling PointにはChordMapのminor pedal poin、BandのCustom5、Rising、32小節、Intro／Endオフが表示され、4枠のNo Motifが灰色、Stopは有効で進捗が出ている。図46のBand一覧はCustom5だけ。調査本文では、Rock IでGuitar Riff、Brassy、Piano Riff、Baritoneが表示され、Styleを切り替える前のChordMapはClassicalだった。3図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` の収録物とSHA-256が一致した。配布素材のBand数は本文のAASY調査を参照した。[原版のStyle切替](../../legacy/windows/docs/analysis/original-gui/ui-14-styleplayer-live.md#選択リストと-style-の切替) · [原版の3図](../../local/evidence/ui-fidelity/UIF-08-04/reference/overview.png)

L・D。UIF-08-02のS4を複製し、Relative Styleに名前順の途中に来る既定BandのDefault、ほか8件のBand、4件のMotifを用意した。合成のStudio CompactはCompact Kit 1件とMotif 0件。Chordmap1のほかにAlternate Mapを登録し、既存の暗黙の既定BandのRecipeと、Band 0・Motif 3を明示したRecipeを用意した。幅ごとに同じ10ファイルを複製した。原版配布素材の直接照合は保留。[素材の作成コード](../../local/evidence/ui-fidelity/UIF-08-04/fixtures.cpp) · [Project参照と幅別複製](../../local/evidence/ui-fidelity/UIF-08-04/setup.py)

## Style確定とCancel

L・I。基準版はStyle切替時にBandとMotifの選択を更新した。Studio Compactには「Default Band」と「Compact Kit」が並び、MotifはNoneのまま有効だった。修正版はStyle所有Bandを実名の名前順で一度ずつ表示し、保存されている既定Bandと明示Bandの区別を項目IDに引き継ぐ。Style所有Bandがない場合は従来のDefault Bandを使う。Motifが0件の場合はNo Motifを表示して欄を無効にした。[基準版の切替後](../../local/evidence/ui-fidelity/UIF-08-04/wide-baseline-compact.txt) · [基準版の余分なBand候補](../../local/evidence/ui-fidelity/UIF-08-04/wide-baseline-compact-extra-band.txt) · [候補更新の実装](../../apps/desktop/src/Main.cpp#L7893)

L。両幅でRelative Styleの全9 Bandと4 Motifを実際に選択した。Room KeysとKeys Pickupを指定してStudio Compactを確定すると、BandはCompact Kitだけ、Motif欄はNo Motifで無効になった。Relative Styleへ戻すと、Defaultが選ばれ、MotifはNoneから4候補を再び選べた。手動指定したAlternate Map、Rising、32小節、Intro／Endオフ、Seed 73、Motif Start Measure 4は往復で保持した。Macは明示したChordMapを保持し、Style確定だけではTransportを開始しない。Cancelの前後で停止中の同じExternalへ戻り、本体のAXと各10ファイルのSHA-256および更新時刻が一致した。Core Audio callbackは48 kHz／256 framesで進み、Transport起動と非ゼロ出力は0だった。[1280 ptの候補順](../../local/evidence/ui-fidelity/UIF-08-04/wide-order.json) · [900 ptの切替前](../../local/evidence/ui-fidelity/UIF-08-04/narrow-configured.jpg) · [900 ptの切替後](../../local/evidence/ui-fidelity/UIF-08-04/narrow-compact.jpg) · [Cancel後](../../local/evidence/ui-fidelity/UIF-08-04/narrow-closed.txt)

## 既存Recipeの再生成と保留

L。確認用コピーで両方のRecipeをRecomposeし、Save FileとSave Projectを実行した。明示Band 0とMotif 3、暗黙の既定BandとMotifなしを、それぞれ再生成前後のRIFF `sphd` 全バイトで確認した。出力Segmentに入ったBandは両方ともDefault。別プロセスで開き直すと、両RecipeのDefaultとそれぞれのBrass Cue／Noneを復元した。Projectと対象2文書を保存し、参照と他7ファイルを保持した。Debug／ReleaseのビルドとCTest各147件が成功した。[明示Bandの別起動](../../local/evidence/ui-fidelity/UIF-08-04/scratch-explicit-recipe.txt) · [暗黙の既定Bandの別起動](../../local/evidence/ui-fidelity/UIF-08-04/scratch-implicit-recipe.txt) · [RIFFとGUIの照合](../../local/evidence/ui-fidelity/UIF-08-04/verify.py)

原版のStyleごとのChordMap自動選択、自動試聴、4枠の独立したMotif試聴、ポップアップの外観は保留。今回は停止状態をCore Audio callbackで確認した。次は図81・83で、Style一覧を開いたままHomeで移動し、Escapeしたときの値・フォーカス・依存項目・演奏状態を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md)
