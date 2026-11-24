# UIF-06-03 Bandを持たない既存Style

## 原版と入力

O。UI04の図09を目視した。DirectMusic Producer 5.3.0.900、2852×1460 px、ツールバー9段、最大化したStyle子窓。ツリーは `FreshStyle > First.stp > Style2` で、Style2の下にBands・Motifs・Patternsが並ぶ。BandsとMotifsは空、Patternsは閉じている。上部は3/8、括弧付きの4分割記号、137.00 BPM、白い空欄のBands、白い未選択のDefault。上段はNativePatternの1行で、Lengthは1、Time Sigは3/8、Groove RangeとDest Rangeはともに0〜100、Embellishmentは空、Chord Rhythmは短い3本線。下段のMotifsは空。図からは空欄の操作可否を判定できない。[原版の図09](../../legacy/windows/docs/analysis/original-gui/figures/style-archive-09-style-opened.jpg) · [UI04の記録](../../legacy/windows/docs/analysis/original-gui/ui-04-style-motif.md#pattern-と-motif-がある-style)

D。Windows側の記録では、旧coreが作成した `first-state.pro`、`First.stp` をコピーして原版で開き、前後で入力のバイトが一致した。Styleのルートに `UNAM` はなく、Project内の `nnam` は `First`。旧coreのテストは3/8・4 grid・137 BPMのStyleに `NativePattern` を作り、生成コードは16バイトの `ptnh`、両範囲0〜100、0の `rhtm` を書く。当時の入力ファイルと `open-proof.json` は今回参照できなかった。[旧Windowsの読込・生成記録](../../legacy/windows/docs/analysis/jazp-contract.md#2026-10-04-新規styleのnative-project保存) · [旧coreのテスト](../../legacy/windows/tests/producer/core_tests.cpp) · [旧coreの生成コード](../../legacy/windows/src/producer/style.cpp)

L。上記の構造をMac側で再現し、Styleのルートを無名にした作業用 `First.stp` と `FreshStyle.pro` を作った。1280／900 ptの図09比較用は16バイトの `ptnh` を使い、明示名 `Style1` の別Styleを同じProjectに置いた。原版の図には別Projectも並ぶ。再現したPROでは `nnam` が `Style`、`rnam` が `First.sty`、`ndsc` が `3/8`。互換性確認用には、Destの2バイトを含まない10バイトの `ptnh` を持つ別入力を作り、無名のStyleだけを開いた。入力の内容、生成方法、照合したバイトを記録した。[入力の生成](../../local/evidence/ui-fidelity/UIF-06-03/prepare.cpp) · [構造とSHA-256の照合](../../local/evidence/ui-fidelity/UIF-06-03/verification.json)

## macOS Release版の差と修正

L・I。修正前はStyle子窓とツリーにファイルのベース名 `First` が出て、Projectを開いた直後はStyleの枝が閉じていた。Styleの初回表示で枝を開き、ルートの名前が空または欠落するStyleに表示用の `Style1`、`Style2` などを付けた。Macでは開いているProjectの文書順を使い、明示名と衝突する番号を飛ばす。図09に合わせた条件では `Style2`、単独では `Style1` になる。表示名はツリー、子窓のタイトル、Style設定に使う。Tempoや拍子だけの編集は `styh` を更新し、無名のまま扱う。[修正前](../../local/evidence/ui-fidelity/UIF-06-03/baseline-matched.jpg) · [Project Treeと表示名](../../apps/desktop/src/Main.cpp) · [Styleの設定](../../apps/desktop/src/editors/StyleEditor.cpp)

L・I。Bandsの空欄とDefaultの未選択枠を白く描き、Bandがない間は操作を無効にした。拍子の隣に分母に応じた既存のグリッド記号を使い、10バイトのPatternヘッダーには画面でDest Range 0〜100を補った。Chord Rhythmの短線は原版と修正後の両幅で左端 x=1198、1204、1210 px、縦位置 y=750〜753 px。修正前は x=1200、1206、1212 px、y=752〜757 px。原版と同じ高さ1460 pxの画像で、上下段の境界の上端は原版y=1062、Macの900 ptでy=1052 px。画面の上下分割と字形には差が残る。[1280×828 pt](../../local/evidence/ui-fidelity/UIF-06-03/wide-initial.jpg) · [900×730 pt](../../local/evidence/ui-fidelity/UIF-06-03/narrow-initial.jpg) · [画像と構造の検証手順](../../local/evidence/ui-fidelity/UIF-06-03/verify.py)

## 操作、別起動とファイル

L。両幅で3/8・137.00、Band空欄とDefaultオフ、NativePatternの1行、空のMotifs、前面とツリーの親子関係を確認した。1280 ptでは空欄とDefaultをクリックしても反応せず、設定を開くと3・8・4を表示した。同じ値でApplyしても変更印は出なかった。明示名のStyle1へ切り替えるとBand1が有効でDefaultがオンになり、Style2へ戻すと空欄へ戻った。Tempoを138に上げると変更印が出て、Undoで137と変更なしに戻った。900 ptではTabが無効な2欄を飛ばし、ツリーで右・下矢印を使うとNativePatternが表でも選択された。[操作記録](../../local/evidence/ui-fidelity/UIF-06-03/accessibility.json) · [900 ptのツリー選択](../../local/evidence/ui-fidelity/UIF-06-03/narrow-tree-selection.jpg)

L。10バイトの入力でも900 ptでDest Range 0〜100を表示した。1280 ptの作業コピーを正常終了後に別プロセスで開くとStyle2、3/8、137.00と空欄が復元された。全作業コピーのSTP・PROは終了後に入力と全バイト一致し、`filh` の参照GUIDとサイズも確認した。既存のStyleテストに無名・拡張ヘッダーのテンポ編集で対象バイトだけが変わる検査を追加した。Release CTestは145件成功。[10バイトの入力](../../local/evidence/ui-fidelity/UIF-06-03/solo-short.jpg) · [別プロセスの画面](../../local/evidence/ui-fidelity/UIF-06-03/wide-reopened.jpg) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-03/ctest-release.log)

UIF-06-03を修正して受入。UI04の掲載画像は累計5/9。原版と同じ入力の再試験、複数Projectにまたがる無名Styleの採番、BandsとDefaultの空欄時の操作、グリッド設定の開き方は保留。次はUIF-06-04でHeartlandのaccordionのツリー項目からコンテキストメニューとPropertiesを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の作業](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
