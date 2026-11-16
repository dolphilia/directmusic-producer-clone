# SEG-15 先行読込と別 Project が Segment Trigger の参照解決に及ぼす影響

DirectMusic Producer 5.3.0.900 の原版コピーで、2つの Project を同じ Producer に開いた。自動で参照先を探したときと、Properties から指定して保存済みのリンクを開き直したときを比較した。本体は946 × 352 px、倍率 x50%。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls。画像の青い光は操作ツールの表示。 [単一 Project の改名・欠落・候補競合](seg-15-segment-reference-recovery.md)

## 入力と識別子

**RefHome** の `A-Caller.sgp`（Caller）の第2小節頭に Primary の Segment Trigger を置いた。全条件で Start Time は **Bar 2、Beat 1、Tick 0**、保存クロックは3072。初期の Caller は、物理ファイル名 **B-Target.sgp**、論理名 **Target**、Segment の GUID `6d5d032e-aad6-5d5a-853d-ec9a0535ba59` を記録する。別に、初期の試験用 Project には存在しないファイル識別子を持つ。

| Project と候補 | 物理ファイル名 | 論理名 | 初期 Caller の Segment GUID との関係 |
| --- | --- | --- | --- |
| RefHome、基本構成 | B-Target.sgp | Alternate | 別 GUID |
| RefHome、同名競合の構成 | B-Target.sgp | Target | 別 GUID |
| RefHome、GUID 一致候補の構成で追加 | C-GuidOnly.sgp | GuidOnly | 一致 |
| RefAway | D-AwayExact.sgp | Target | 一致 |

参照先の物理名・論理名・Segment GUID は、Caller の `DMRF` に保存される。ファイル識別子は `jzfr` の先頭16バイトで、対象 Project の `LIST file` 内の `filh` の先頭16バイトと照合した。Segment GUID とファイル識別子は別の値。実験ごとに凍結入力を複製した。 [固定入力とハッシュ](../../../work/original-gui/SEG-15-reference-project-order/20261116T034515548Z/fixture.json) · [入力の作成・識別子を読むコード](../../../work/original-gui/SEG-15-reference-project-order/20261116T034515548Z/prepare_reference_projects.py)

## 1. 保存済みリンクがない場合の自動選択と候補一覧

同じ構成で、RefAway を開くだけの場合と、その **D-AwayExact.sgp > Target** を先に開く場合を比較した。いずれも次に RefHome を開き、Caller を最初に読み込む操作を行った。

| Caller を開く直前の条件 | 開いた直後 | キャンセル後または選択済みの Properties |
| --- | --- | --- |
| RefAway を開き、候補文書のエディターは閉じている。RefHome の B は Alternate | **Open 'Target' Segment** が出る | Segment 欄が空。候補に **RefAway: Target**、**RefHome: Alternate**、**RefHome: Caller** |
| RefAway の Target をエディターで先に開く。RefHome の B は Alternate | 同じ指定画面が出る。Target のエディターは背面に残る | キャンセル後は Segment 欄が空。同じ3件を表示 |
| RefAway の Target を先に開く。RefHome の B も論理名が Target | 指定画面が出ず、Trigger に **Target** | 現在値は **RefHome: Target**。候補は **RefAway: Target**、**RefHome: Caller**、**RefHome: Target** |
| RefHome だけを開き、GUID のみ一致する **GuidOnly** をエディターで先に開く | **Open 'Target' Segment** が出る | キャンセル後は Segment 欄が空。候補に **RefHome: Alternate**、**RefHome: Caller**、**RefHome: GuidOnly** |

指定ダイアログは501 × 306 px。初期フォルダーは **RefHome**、入力欄は空で、フィルターは **Segment Files (*.sgt;*.sgp)**。キャンセルで Caller の第2小節のセルは **Empty** になり、Primary と時刻は保持された。Caller を保存せずに閉じたケースでは、初期の参照がディスク上に残った。

同名競合のケースで Caller を Ctrl+S すると、`DMRF` は RefHome の **B-Target.sgp**、**Target**、B の GUID `79aa1313-35ac-529c-8445-00e6c8c63f27`。保存されたファイル識別子も RefHome 側の B の登録値と一致した。先に開いた RefAway 側の、初期の Segment GUID が一致する候補は、候補リストに表示された。 [同名競合の保存](../../../work/original-gui/SEG-15-reference-project-order/20261116T034515548Z/snapshots/Contested/saved/RefHome/A-Caller.sgp) · [先行読込時の指定画面の記録](../../../work/original-gui/SEG-15-reference-project-order/20261116T034515548Z/captures/14-preloaded-caller-outcome-a11y.json)

![両 Project を開いた時点。RefAway の Target のエディターは未読込](figures/seg-ref-order-01-dormant-both.jpg)

![RefAway を開いていても、Caller を開くと RefHome 内を初期表示する指定画面が出る](figures/seg-ref-order-02-dormant-dialog.jpg)

![ファイル指定をキャンセル。両 Project が残り、Caller の第2小節は Empty](figures/seg-ref-order-03-dormant-empty.jpg)

![RefAway のエディターを開く前から、Properties の候補に RefAway: Target が出る](figures/seg-ref-order-04-dormant-options.jpg)

![比較条件。RefAway の Target をエディターで先に開いた状態](figures/seg-ref-order-05-away-target-open.jpg)

![RefAway の Target を先に開いた場合も、Caller を開くと指定画面が出る](figures/seg-ref-order-06-preloaded-dialog.jpg)

![先行読込条件でキャンセルした後の候補。RefAway と RefHome の両方が並ぶ](figures/seg-ref-order-07-preloaded-options.jpg)

![同名競合では RefHome: Target が現在値](figures/seg-ref-order-18-competing-properties.jpg)

![同名の RefAway: Target と RefHome: Target が候補に並び、現在値は RefHome: Target](figures/seg-ref-order-19-competing-options.jpg)

![同じ Project で GUID だけ一致する GuidOnly を開いていても、指定画面が出る](figures/seg-ref-order-20-guid-only-picker.jpg)

![GUID 一致候補のケース。GuidOnly は Properties から選べる](figures/seg-ref-order-21-guid-only-options.jpg)

## 2. Properties から別 Project へリンクを保存

RefAway の Target を先に開いた条件で、指定画面をキャンセルして第2小節の Empty を選び、F11。**Segment/Motif Trigger Properties → Segment** のコンボを開き、**RefAway: Target** を選んだ。Segment 欄に選択した値が表示され、同じ Trigger のラベルが **Target** になった。Caller を Ctrl+S すると、次の値が保存された。

| 保存した箇所 | 値 |
| --- | --- |
| `DMRF` の物理名・論理名 | D-AwayExact.sgp / Target |
| `DMRF` の Segment GUID | `6d5d032e-aad6-5d5a-853d-ec9a0535ba59` |
| `jzfr` の先頭16バイト | `66f9f6b9-3e40-4299-bc9d-7923d11dcf79` |
| ファイル識別子が一致する登録行 | RefAway.pro の D-AwayExact.sgp |

保存後も RefHome フォルダーの .sgp は A と B の2件、RefAway は D の1件。対象は RefAway の D のまま保持された。標準のファイル指定画面から外部 .sgp を選ぶ操作は、前回の RefMoveStudy でファイルの取込まで照合した。 [保存直後の Caller](../../../work/original-gui/SEG-15-reference-project-order/20261116T034515548Z/snapshots/PreloadedAway/away-linked/RefHome/A-Caller.sgp) · [ファイル指定画面からの取込の前回調査](seg-15-segment-reference-recovery.md#5-ファイル指定で-project-外から復元)

![Properties の一覧から RefAway: Target を選んだ直後](figures/seg-ref-order-08-explicit-away.jpg)

## 3. 参照先の Project の閉鎖と再読込

### 参照元を開いたまま閉じる

Project Tree で RefAway を選び、**File → Close Project RefAway**。464 × 242 px の確認が開き、他の開いている Project がリンクを解除する旨と、対象 **D-AwayExact.sgp** の作業用絶対パスが表示された。下段は **Yes** と **No**。撮影時はスクリーンキーボードが確認上部に重なったため、文言と一覧の絶対パスはアクセシビリティ記録も照合した。 [閉鎖確認の全文と一覧](../../../work/original-gui/SEG-15-reference-project-order/20261116T034515548Z/captures/21-away-close-settled-a11y.json)

- **No** では RefAway と RefHome の両方が開いたまま。Caller の Segment 欄は **RefAway: Target**。
- **Yes** では RefAway が Tree から消え、開いたままの Caller は **Empty** に変わった。Segment 欄は空で、Primary と **2 / 1 / 0** は保持。ディスク上の Caller はリンクを明示保存した直後と一致した。
- Caller を開いたまま、同じ RefAway を開き直すと、候補に **RefAway: Target** が戻った。Trigger は **Empty** のまま。Caller を保存せずに RefHome を閉じた。

![Close Project RefAway の確認。下段に Yes と No](figures/seg-ref-order-09-external-close-confirm.jpg)

![確認の No のあとも Caller の Segment 欄は RefAway: Target](figures/seg-ref-order-10-no-keeps-link.jpg)

![確認の Yes のあと。RefAway が消え、Caller のセルが Empty](figures/seg-ref-order-11-close-yes-empty.jpg)

![閉鎖直後の Empty の Properties。Primary と時刻を保持](figures/seg-ref-order-12-empty-properties.jpg)

![Caller を開いたまま RefAway を再び開いた。Trigger は Empty のまま](figures/seg-ref-order-13-live-away-reopened.jpg)

![RefAway を開き直すと候補の RefAway: Target は戻る](figures/seg-ref-order-14-live-away-options.jpg)

### 同じ Caller を別起動で開く

Trigger の保存済みファイルを保持したまま通常終了した。別の2回の起動で次を比較した。

| 起動後、Caller を開くときの条件 | 観測した表示 |
| --- | --- |
| RefHome のみを開く | **Open 'Target' Segment**。キャンセルすると **Empty** |
| RefAway を先に開き、次に RefHome を開く。RefAway の Target のエディターは開いていない | 指定画面を挟まず **Target**。F11 の現在値は **RefAway: Target**。RefAway の D に展開用のプラスが付く |

両再起動で Caller の保存ファイルは、リンクを明示保存した直後とバイト単位で一致した。閉鎖中の Empty は画面上で確認し、再起動による比較には保存済みリンクを使った。 [RefHome だけの状態で開いたときの保存ファイル](../../../work/original-gui/SEG-15-reference-project-order/20261116T034515548Z/snapshots/PreloadedAway/home-only-reopen/RefHome/A-Caller.sgp) · [両 Project を開いて復元した場合の保存ファイル](../../../work/original-gui/SEG-15-reference-project-order/20261116T034515548Z/snapshots/PreloadedAway/both-reopen/RefHome/A-Caller.sgp)

![別起動で RefHome だけを開いた場合の Open 'Target' Segment](figures/seg-ref-order-15-home-only-picker.jpg)

![別起動で RefAway と RefHome を開いて Caller を読むと Target が戻る](figures/seg-ref-order-16-both-cold-restored.jpg)

![ファイル指定を挟まず復元した RefAway: Target の Properties](figures/seg-ref-order-17-restored-properties.jpg)

## 4. ファイル識別子だけを差し替えた対照試験

復元できた両 Project と .sgp を複製し、Caller の `jzfr` の先頭16バイトを別の値 `e8de2e3f-eb11-52f5-b376-4823b6949e8d` に置き換えた。Caller の `DMRF` には D-AwayExact.sgp、Target、D の Segment GUID が残る。両 .pro と他の .sgp は、復元できた条件のコピーと一致した。新しい識別子は RefAway のファイル登録にない。

別プロセスで、RefAway、RefHome の順に開き、Caller を読むと **Open 'Target' Segment** が出た。同じ参照ファイル名・論理名・Segment GUID を持つ対照では、ファイル識別子の一致の有無で表示が分かれた。ファイル指定をキャンセルし、RefAway 側の Target を事前に開かずに、Properties の候補から **RefAway: Target** を選んで Ctrl+S。ファイル識別子が元の RefAway 側の登録値に戻り、Caller のファイル全体も、元のリンクを明示保存したバイト列と一致した。 [差し替えの入力と元の識別子](../../../work/original-gui/SEG-15-reference-project-order/20261116T034515548Z/wrong-file-id.json) · [差し替え手順](../../../work/original-gui/SEG-15-reference-project-order/20261116T034515548Z/prepare_wrong_file_id.py) · [修復後の Caller](../../../work/original-gui/SEG-15-reference-project-order/20261116T034515548Z/snapshots/WrongFileID/repaired/RefHome/A-Caller.sgp)

![ファイル識別子だけを差し替えると、両 Project を開いていても指定画面が出る](figures/seg-ref-order-22-file-id-picker.jpg)

![RefAway の候補を Properties で選び直すと Segment 欄が RefAway: Target に戻る](figures/seg-ref-order-23-file-id-repaired.jpg)

## 実行記録

- 5ケース・23時点・118ファイルを照合した。Caller の Trigger 時刻と参照以外の Sequence イベント、表示設定、Marker を比較し、候補ファイルは各試験の凍結入力と一致した。 [照合コード](../../../work/original-gui/SEG-15-reference-project-order/20261116T034515548Z/audit_reference_projects.py) · [登録ファイル識別子・ハッシュ・画面の照合結果](../../../work/original-gui/SEG-15-reference-project-order/20261116T034515548Z/audit.json)
- 初回の条件切替で、Project を開いた状態から Producer を終了すると、次の起動で試験 Project のルートが自動復元された。両 Project を明示的に閉じてから起動し直し、先行読込の比較は空の Project Tree から実施した。 [自動復元を確認した画面](../../../work/original-gui/SEG-15-reference-project-order/20261116T034515548Z/captures/10-unexpected-restored-projects-0.jpg)
- 終了時は元の原版コピー1件のみ。Project を閉じ、最大化して x50%、View は調査用4項目。 [24枚の出典・寸法・ハッシュ](../../../work/original-gui/SEG-15-reference-project-order/20261116T034515548Z/published-figures.json) · [終了時のプロセス](../../../work/original-gui/SEG-15-reference-project-order/20261116T034515548Z/captures/99-original-processes.json)

![終了時の View。Project Tree、Standard Toolbar、Status Bar、Transport Controls のみオン](figures/seg-ref-order-24-final-view.jpg)
