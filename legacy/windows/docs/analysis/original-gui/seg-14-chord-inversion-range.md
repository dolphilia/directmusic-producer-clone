# SEG-14　Chord Inversion の Legal? と Pattern Part の音域

[調査計画](README.md) · [Chord の鍵盤](seg-14-chord.md) · [Part の音域](seg-14-pattern-part-defaults.md) · [コード変更と Chord Level](seg-14-pattern-chord-range.md) · [比較素材](../../../work/original-gui/SEG-14-chord-inversion/20261115T114029150008Z/fixture.json) · [保存値と MIDI イベント](../../../work/original-gui/SEG-14-chord-inversion/20261115T114029150008Z/measurements.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー。全景1280×752 px、Chord Properties 391×200 px。青い光と太い黒矢印は操作ツールの表示。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls。MIDI 採取時は Wave/MIDI Export Toolbar を追加し、Tempo Modifier を x100% にした。

## 校正と比較素材

内蔵 Pattern は6小節、1/4・4グリッド、100 BPM。第1小節に **1CM7**、第3小節に **2BM7**。PChannel 11、Variation 1、Part の Default Play Mode は **Chord/Scale**。Part の **Chord Level 3**、音域の自動設定はオフ。

校正用 CalInv の最初の2小節に **C5、D5、E5、F5、G5、A5、B5** を Insert で入れた。原版保存のノートレコードを採用し、開始グリッドをずらした2組を 2BM7 の区間に置いた。片方は Music Value のオクターブ部分を1つ下げた。書き出した校正の7音は **60、62、64、65、67、69、71**。各音の長さは191 tick、Velocity 100。広い音域と狭い音域の21音は保存レコードが一致する。 [校正の保存](../../../work/original-gui/SEG-14-chord-inversion/20261115T114029150008Z/saved/37-calibration-native.sgp) · [校正の MIDI](../../../work/original-gui/SEG-14-chord-inversion/20261115T114029150008Z/midi/M04-calibration-native.mid) · [比較素材の作り方](../../../work/original-gui/SEG-14-chord-inversion/20261115T114029150008Z/add_inversion_cases.py)

予備素材で生成したレコードは音高が校正と一致しなかった。原版の Insert で得た保存レコードには、予備素材のゼロ埋めと異なるバイトがオフセット21に含まれた。予備試験は候補の画面確認に用いた。発音の比較表は原版保存から作った素材を使う。 [予備試験と校正](../../../work/original-gui/SEG-14-chord-inversion/20261115T114029150008Z/measurements.json)

![校正用の空のピアノロール。第1小節は1CM7、第3小節は2BM7](figures/chord-inversion-01-31-calibration-before-0.jpg)

![最初の C5 を Insert した直後](figures/chord-inversion-02-33-insert-c5-0.jpg)

![原版で入力した C5〜B5 の7音](figures/chord-inversion-03-34-calibration-note-shape-0.jpg)

![校正の B5。Velocity 100、Playmode Default](figures/chord-inversion-04-35-calibration-note-properties-1.jpg)

![校正の先頭再生](figures/chord-inversion-05-m04-calibration-native-c-0.jpg)

![広い音域の素材。原版の7音と 2BM7 側の組](figures/chord-inversion-06-42-legal-wide-open-0.jpg)

![Low C0、High G10、Chord/Scale、Chord Level 3](figures/chord-inversion-07-43-legal-wide-part-part-1.jpg)

![Low G4、High G6。自動設定はオフ](figures/chord-inversion-08-48-legal-narrow-part-part-1.jpg)

## Chord Inversion の候補と Legal?

1. Chord 行の第3小節 **2BM7** を選び **F11 > Chord Inversion**。ダイアログは上から Level 4、3、2、1。各段に元の鍵盤、**Next**、右の候補鍵盤、**Legal?**、緑の試聴ボタンが横に並ぶ。上部に **2B／M7**。
2. Level 3 の **Next**（ダイアログ左上から185, 126）で、ルート位置、第1転回、第2転回、第3転回、ルート位置の順に右の鍵盤が循環する。左の鍵盤は元の並びを保つ。ルート位置の **Legal?**（339, 130）をクリックした試行ではチェックが残った。
3. 第1・第2・第3転回の候補では Legal? を個別に外せる。禁止した候補も Next で選び直せる。Level 2 の Next を押したとき、こちらの第1転回は許可されたままだった。
4. **Chord/Scale** タブへ戻り、右上の × で閉じ、**File > Save**。本比較ではあらかじめ Chord 行の右クリックから **Keep Constant > Functionality** を選んだ。

![2BM7 の Chord Inversion。4レベルのルート位置](figures/chord-inversion-09-13-b-root-positions-inversion-1.jpg)

![ルート位置の Legal? をクリック。チェックはオン](figures/chord-inversion-10-14-root-legal-click-1.jpg)

![Level 3 の第1転回。右側の音の並びが変化](figures/chord-inversion-11-15-level-three-next-1.jpg)

![第1転回の Legal? をオフ](figures/chord-inversion-12-16-l3-first-illegal-1.jpg)

![Level 3 の第2転回](figures/chord-inversion-13-17-l3-second-1.jpg)

![第2転回もオフ](figures/chord-inversion-14-18-l3-second-illegal-1.jpg)

![Level 3 の第3転回](figures/chord-inversion-15-19-l3-third-1.jpg)

![第3転回もオフ](figures/chord-inversion-16-20-l3-third-illegal-1.jpg)

![Next でルート位置へ戻る。Legal? はオン](figures/chord-inversion-17-21-l3-wrap-root-1.jpg)

![Level 2 の第1転回。Level 3 の禁止と独立](figures/chord-inversion-18-22-l2-first-other-level-1.jpg)

![Chord 行のコンテキストメニュー](figures/chord-inversion-19-50-keep-functionality-context-1.jpg)

![Keep Constant の Functionality](figures/chord-inversion-20-50-keep-functionality-keep-submenu-2.jpg)

![比較用の 2BM7。全候補から開始](figures/chord-inversion-21-51-main-b-inversion-inversion-1.jpg)

![比較用素材の第2転回。Legal? オン](figures/chord-inversion-22-53-second-candidate-1.jpg)

![比較用素材の第2転回を禁止](figures/chord-inversion-23-54-second-candidate-off-1.jpg)

![Chord/Scale へ戻って設定を反映](figures/chord-inversion-24-55-accept-second-only-1.jpg)

![LegalNarrow.sgp を原版で保存](figures/chord-inversion-25-57-narrow-second-off-file-menu-1.jpg)

![狭い音域で第1転回を禁止](figures/chord-inversion-26-60-narrow-first-off-1.jpg)

![第2転回へ戻ると Legal? がオフ](figures/chord-inversion-27-61-narrow-second-already-off-1.jpg)

![第3転回も禁止](figures/chord-inversion-28-63-narrow-third-off-1.jpg)

![一周するとルート位置のチェックが見える](figures/chord-inversion-29-64-narrow-back-root-1.jpg)

![Level 2 に切り替えると候補は引き続き許可](figures/chord-inversion-30-65-narrow-level2-preview-1.jpg)

## 音域と転回許可を変えた MIDI

Low／High は広い音域が **0〜127（C0〜G10）**、狭い音域が **55〜79（G4〜G6）**。2BM7 の第1組は **71、73、75、76、78、80、82**、第2組は **83、85、87、88、90、92、94**。狭い音域の試行でも上限79を超える9音が出た。Play From Start で比較した21音の Note On／Off は、どの試行でもキー、時刻、Velocity、長さが一致した。

第2転回を禁止すると、2BM7 の Level 3 の転回マスクは **0xFFFFFF → 0xF0FF0F**。第1〜第3転回をすべて禁止した保存では **0x000000**。ルート位置は画面で許可されたまま。1CM7 と、2BM7 のほかの3レベルのコードは同じ。編集の前後で、21音のノートレコードは一致した。比較した条件は単独の内蔵 Pattern。同じ21音を外部 Style から再生した追試では、High を越えたノートが転回許可と Chord Level に応じて変わった。緑の鍵盤ボタンの録音では、禁止した候補も4音を低い方から試聴できた。 [候補別試聴](seg-14-chord-audition.md) · [外部 Style のコード転回](seg-14-external-style-inversion.md) · [同梱ヘルプの Chord Inversion](../../../../../work/analysis/original-manual-session/20261010T031624075Z/help-extracted/htm/chordinversiontab.htm) · [同梱ヘルプの音域](../../../../../work/analysis/original-manual-session/20261010T031624075Z/help-extracted/htm/inversionboundaries.htm)

| 条件 | Low〜High | Level 3 の転回マスク | 1CM7 | 2BM7 第1組 | 2BM7 第2組 | 素材と出力 |
| --- | --- | --- | --- | --- | --- | --- |
| 広い音域、全候補を許可 | 0〜127 | 0xFFFFFF | 60／62／64／65／67／69／71 | 71／73／75／76／78／80／82 | 83／85／87／88／90／92／94 | [SGP](../../../work/original-gui/SEG-14-chord-inversion/20261115T114029150008Z/inputs/PatternExtra/LegalWide.sgp) · [MIDI](../../../work/original-gui/SEG-14-chord-inversion/20261115T114029150008Z/midi/M05-legal-wide-all.mid) |
| 狭い音域、全候補を許可 | 55〜79 | 0xFFFFFF | 60／62／64／65／67／69／71 | 71／73／75／76／78／80／82 | 83／85／87／88／90／92／94 | [SGP](../../../work/original-gui/SEG-14-chord-inversion/20261115T114029150008Z/inputs/PatternExtra/LegalNarrow.sgp) · [MIDI](../../../work/original-gui/SEG-14-chord-inversion/20261115T114029150008Z/midi/M06-legal-narrow-all.mid) |
| 狭い音域、第2転回を禁止 | 55〜79 | 0xF0FF0F | 60／62／64／65／67／69／71 | 71／73／75／76／78／80／82 | 83／85／87／88／90／92／94 | [SGP](../../../work/original-gui/SEG-14-chord-inversion/20261115T114029150008Z/saved/57-narrow-second-off.sgp) · [MIDI](../../../work/original-gui/SEG-14-chord-inversion/20261115T114029150008Z/midi/M07-narrow-second-off.mid) |
| 狭い音域、ルート位置だけ許可 | 55〜79 | 0x000000 | 60／62／64／65／67／69／71 | 71／73／75／76／78／80／82 | 83／85／87／88／90／92／94 | [SGP](../../../work/original-gui/SEG-14-chord-inversion/20261115T114029150008Z/saved/68-narrow-root-only.sgp) · [MIDI](../../../work/original-gui/SEG-14-chord-inversion/20261115T114029150008Z/midi/M08-narrow-root-only.mid) |
| 広い音域、ルート位置だけ許可 | 0〜127 | 0x000000 | 60／62／64／65／67／69／71 | 71／73／75／76／78／80／82 | 83／85／87／88／90／92／94 | [SGP](../../../work/original-gui/SEG-14-chord-inversion/20261115T114029150008Z/saved/79-wide-root-only.sgp) · [MIDI](../../../work/original-gui/SEG-14-chord-inversion/20261115T114029150008Z/midi/M09-wide-root-only.mid) |
| 狭い音域、再読込したルート位置のみ | 55〜79 | 0x000000 | 60／62／64／65／67／69／71 | 71／73／75／76／78／80／82 | 83／85／87／88／90／92／94 | [SGP](../../../work/original-gui/SEG-14-chord-inversion/20261115T114029150008Z/saved/68-narrow-root-only.sgp) · [MIDI](../../../work/original-gui/SEG-14-chord-inversion/20261115T114029150008Z/midi/M10-narrow-root-reopened.mid) |
| 狭い音域、第1・第2転回を再許可 | 55〜79 | 0x07F07F | 60／62／64／65／67／69／71 | 71／73／75／76／78／80／82 | 83／85／87／88／90／92／94 | [SGP](../../../work/original-gui/SEG-14-chord-inversion/20261115T114029150008Z/saved/99-narrow-all-restored.sgp) · [MIDI](../../../work/original-gui/SEG-14-chord-inversion/20261115T114029150008Z/midi/M11-narrow-all-functionality.mid) |

![View から Wave/MIDI Export Toolbar を表示](figures/chord-inversion-31-45-main-midi-view-1.jpg)

![広い音域、全候補を許可した先頭再生](figures/chord-inversion-32-m05-legal-wide-all-c-0.jpg)

![狭い音域、全候補を許可した 2BM7 の区間](figures/chord-inversion-33-m06-legal-narrow-all-b-0.jpg)

![狭い音域、第2転回を禁止した比較](figures/chord-inversion-34-m07-narrow-second-off-b-0.jpg)

![狭い音域、ルート位置のみ](figures/chord-inversion-35-m08-narrow-root-only-b-0.jpg)

![広い音域のピアノロールを縮小](figures/chord-inversion-36-72-wide-expanded-pitch-range-0.jpg)

![広い音域でも Level 3 の第3転回まで禁止](figures/chord-inversion-37-76-wide-off-3-1.jpg)

![広い音域、ルート位置のみ](figures/chord-inversion-38-m09-wide-root-only-b-0.jpg)

![狭い音域、Functionality で第1・第2転回を再許可](figures/chord-inversion-39-m11-narrow-all-functionality-b-0.jpg)

## 開き直した後の状態

同じ Producer で Project を閉じて開き直した。**LegalNarrow** の Part は **G4〜G6、Chord Level 3**。2BM7 の第1・第2・第3転回の Legal? はオフのまま。再読込後の MIDI も同じ21音だった。再表示した時点では第3転回が選ばれていた。最初の Next でルート位置へ戻り、Legal? をクリックしてもチェックは残った。続く操作で第1・第2転回を再許可した。この保存では第3転回はオフ。マスクは **0x07F07F**、素材の初期値は **0xFFFFFF**。この状態の Functionality でも同じ21音だった。

終了時は Producer 1プロセス、Project を閉じ、View は調査用の4項目、Tempo Modifier は x50%。

![再読込のため Project を閉じる](figures/chord-inversion-40-81-close-before-readback-file-1.jpg)

![同じ Project を開き直した LegalNarrow](figures/chord-inversion-41-83-reopened-narrow-open-0.jpg)

![再読込した G4〜G6 と Chord Level 3](figures/chord-inversion-42-84-reopened-part-part-1.jpg)

![再読込後も第1転回は禁止](figures/chord-inversion-43-87-reopened-first-off-1.jpg)

![再読込後も第2転回は禁止](figures/chord-inversion-44-88-reopened-second-off-1.jpg)

![再読込後も第3転回は禁止](figures/chord-inversion-45-89-reopened-third-off-1.jpg)

![再読込後の再生](figures/chord-inversion-46-m10-narrow-root-reopened-b-0.jpg)

![Next でルート位置。Legal? をクリックしてもオン](figures/chord-inversion-47-95-restore-first-1.jpg)

![第1転回の Legal? をオンに戻す](figures/chord-inversion-48-96-restore-second-1.jpg)

![第2転回の Legal? をオンに戻す](figures/chord-inversion-49-97-restore-third-1.jpg)

撮影 51 枚を掲載。原版保存 6 点と MIDI 11 本を照合した。MIDI の音高比較は Pattern の **Play From Start**。 [照合](../../../work/original-gui/SEG-14-chord-inversion/20261115T114029150008Z/audit.json) · [元画像と寸法](../../../work/original-gui/SEG-14-chord-inversion/20261115T114029150008Z/published-figures.json)

![調査終了時の View の4項目](figures/chord-inversion-50-106-final-view-1.jpg)

![Project を閉じ、Tempo Modifier を x50% に戻した Producer](figures/chord-inversion-51-108-final-idle-0.jpg)
