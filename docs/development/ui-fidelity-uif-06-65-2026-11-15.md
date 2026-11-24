# UIF-06-65 別起動直後のStyle Track Seedと試聴

## 原版の資料と比較条件

O。図25はFile > Exit後の別起動で、青く選択されたProject2だけがTreeに見える。子窓は開かず、Transportの再生ボタンは無効。図26はTreeからSegment2を開き直し、Enableオンと、Edit Variation Seedで1全体が選択された状態。図27は設定変更前の最初のMIDI収録で、第4小節の再生カーソルが見える。本文の記録では、この条件の3回は互いに異なる音高列で、いずれも再起動前のSeed 1と異なった。本文と3図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` の内容とSHA-256が一致した。リンク先の原版生SMF、SGP、プロセス記録は作業ツリーとGit履歴で見つからず、掲載画像と本文を比較に用いた。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-style-seed.md#別起動と同じプロセスでの-project-再読込) · [図25](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-25-relaunch.jpg) · [図26](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-26-relaunch-seed.jpg) · [図27](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-27-relaunch-play.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-65/reference.sha256)

L。UIF-06-64のSeed 1／Enable 1の合成Project2を幅ごとに複製した。Segment2は8小節・4/4・240 BPM・Repeat 0で、外部Style1の1 PatternとPChannel 1の4 Variationを使う。macOS 15.6.1のReleaseで、File > Quitの終了コード0とプロセス終了を確認した。同じ起動設定を指定した別プロセスはProjectのパスを起動引数に渡さず、`last-project` から作業コピーを復元した。試聴と撮影は1280／900 pt、画像は2560×1656／1800×1656 px。900 ptは起動後に幅を調整し、Timelineは終了前に保存した縮小状態を使った。[Seed 1の保存版](ui-fidelity-uif-06-64-2026-11-15.md#midiと保存の照合) · [Fileの終了項目](../../local/evidence/ui-fidelity/UIF-06-65/wide-prepare-file.txt) · [再起動の引数・PID・保存の照合](../../local/evidence/ui-fidelity/UIF-06-65/verification.json)

## Treeの復元とフォーカス

L。修正前もProject2は畳まれ、子窓は開かず、Primary未選択で再生は無効だった。Treeの選択色は灰色で、原版図の青いフォーカス枠と異なった。起動時の自動復元でTreeを表示している場合、本体がキー入力を受け取れる時点で、畳まれたProjectルートへフォーカスを渡すようにした。修正後は両幅で青い選択と点線枠が現れ、Treeをクリックせず右矢印を押すと子行が表示された。Segment2.sgpを開いて子窓を最大化し、F11からSeed Variationsを開いた。EnableオンとSeed 1の全選択を照合し、Cancelで戻った。原版の空欄に対するMacの `No primary` 表示、タイトルバー、収録行とChord行には外観差が残る。[修正箇所](../../apps/desktop/src/Main.cpp#L1480) · [修正前](../../local/evidence/ui-fidelity/UIF-06-65/wide-before-focus-detail.jpg) · [1280 ptの修正後](../../local/evidence/ui-fidelity/UIF-06-65/wide-after-focus-detail.jpg) · [900 ptの右矢印後](../../local/evidence/ui-fidelity/UIF-06-65/narrow-tree-expanded.txt) · [復元後のSeed 1](../../local/evidence/ui-fidelity/UIF-06-65/narrow-seed-one.txt)

## 別起動直後の演奏と保存

L。Edit SeedのCancel後、Enableを操作せずに書き出し行を表示し、Play From Startから各幅3回を収録した。両幅とも最初の第4小節で赤いカーソル、240.00、収録ランプ、Elapsed／Offset 3.499秒を確認した。修正後の6本は全バイト一致し、前回のSeed 1と同じ `72, 84, 84, 60, 72, 60, 48, 84` だった。修正前の1280 ptの3本も同じ結果。SMFでPPQN 768、4/4、250,000 µs／拍、PChannel 1の第1・第3拍のNote On 16件と各192 tickのNote Offを確認。48 kHzの監視は8.000秒・24,576 tickで自然終了し、収録欠落は0だった。各5ファイルの内容と更新時刻は複製元と一致し、`psrd` はSeed 1／Enable 1。Release CTestは145件すべて成功した。[第4小節の収録](../../local/evidence/ui-fidelity/UIF-06-65/wide-r1-midplay.jpg) · [SMFとファイルの照合](../../local/evidence/ui-fidelity/UIF-06-65/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-65/ctest-release.log)

I・L。原版の再起動直後の3列はMacの固定列と異なる。Style Trackの現行実装では保存済みのEnableと非ゼロのSeedを読込直後から使う。既存の回帰は、読込後の固定Seedの保存値とWAVの反復一致を検証している。今回は同じ設定の試聴と書き出しから同じ演奏を得られることを優先し、Macで固定Seedを適用する判断を記録した。原版で表示値が復元されても最初の試聴に反映されない現象は、確認できた条件とともに保留する。[試聴のSeed設定](../../apps/desktop/src/playback/SegmentPlayback.cpp#L639) · [読込後のWAV回帰](../../tests/segment_ref_tests.cpp#L347)

## 判定と次のケース

図25〜27を目視（累計27／36）。別起動のTree、子窓と再生の初期状態、右矢印での展開、SeedとEnableの復元を修正して受入。原版の再起動直後の音高変動、生SGP・SMFとの直接比較、残る外観差、実音・物理MIDIは保留。次は図28〜30でEnableをオフ／オンし、値1と演奏を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース) · [資料台帳](../plans/macos-original-gui-source-register.md)
