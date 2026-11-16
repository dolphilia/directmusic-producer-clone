# SEG-15 Sequence と Marker のグループ間・文書間の貼り付け

2026-11-15、DirectMusic Producer 5.3.0.900 の作業コピーを使用。最大化した親子ウィンドウで本体を1280 × 752 pxで撮影した。座標は本体画像左上を原点とする。画像の青い光は操作ツールの表示。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls の4項目をオンにした。音楽は停止した状態で操作した。 [撮影画像38枚と操作記録](../../../work/original-gui/SEG-15-cross-group-paste/20261115T025610359Z/published-figures.json)

## 入力と比較方法

`SequenceGroups` と `MarkerGroups` の各 Project に `A-Source.sgp`（A）と `B-Other.sgp`（B）がある。両方の文書で TimeSig は Group 1–2、4/4、長さは4小節。第1小節頭は0クロック、1拍は768、1 Grid は192。Timeline は画像上で1小節約96 px。A の Group 1 をコピー元、A または B の Group 2 を貼り付け先とした。Group 1 に置いたイベントは、操作後の各保存ファイルで元と一致した。

既存の原版保存データを基に検証用のイベントとグループを指定して入力を作成した。凍結入力から複製した `session/` だけを原版で開いた。保存のたびに Ctrl+S を使い、両文書を採取して RIFF のトラック、グループ、イベントの値を照合した。 [混在入力の作成](../../../work/original-gui/SEG-15-cross-group-paste/20261115T025610359Z/make_fixture.py) · [分離入力の作成](../../../work/original-gui/SEG-15-cross-group-paste/20261115T025610359Z/make_separate_fixtures.py) · [分離入力のハッシュとパス](../../../work/original-gui/SEG-15-cross-group-paste/20261115T025610359Z/separate.json) · [採取した62ファイルの照合](../../../work/original-gui/SEG-15-cross-group-paste/20261115T025610359Z/audit.json)

最初の `GroupClipboard` は、各文書に Sequence と Marker を2本ずつ置いた構成で、Band は含まない。A を開くと白い子ウィンドウが現れ、その後に `SEGMEN~1.OCX` が `0xc0000005`（オフセット `0x0002b8a5`）で異常終了した。後続のイベントには同じオフセットの `0xc000041d` があった。子ウィンドウの中で編集する前の終了で、原因は未特定。前のプロセスが終了したことを確認して1件だけ起動し、Sequence と Marker を別 Project に分けて Band0 を加えた構成で調査した。 [混在入力の条件](../../../work/original-gui/SEG-15-cross-group-paste/20261115T025610359Z/run.json) · [Windows の異常終了イベント](../../../work/original-gui/SEG-15-cross-group-paste/20261115T025610359Z/captures/10-open-status.json)

![混在入力を開いた直後。白い子ウィンドウの段階でプロセスが異常終了した](figures/group-paste-01-combined-open.jpg)

## 1. Sequence

### 同じ文書の Group 1 から Group 2

A の上段は Group 1、PChannel 1 の **From**。下段は Group 2、PChannel 3 の **To**。上段の音符を選び Ctrl+A、Ctrl+C を実行した。元の2音は MIDI 60 と 64（192、576クロック）、長さ144クロック、ベロシティ100。

下段の第2小節頭付近の空セル（x=372、y=544）を左クリック。薄黄色のアクティブ行が下段に移り、クリック位置に赤い位置線が出た。上段の2音は青表示に戻った。同じセルを右クリックして **Paste** を開くと **Merge** と **Overwrite** が有効。先に **Merge** を使い、Undo で元の状態に戻してから同じセルに **Overwrite** を使った。

![SequenceGroups の初期状態。上段 From に2音、下段 To に5音](figures/group-paste-02-seq-initial.jpg)
![Ctrl+A 後。上段の From にある2音を選択](figures/group-paste-03-seq-donor-selected.jpg)
![Group 2 の右クリックメニュー。Paste に Merge と Overwrite](figures/group-paste-04-seq-context-paste.jpg)
![同じ文書の Merge 後。上段に元の2音、下段では追加した2音が赤](figures/group-paste-05-seq-same-merge.jpg)
![Merge 後の Edit メニュー。Undo Insert Sequence](figures/group-paste-06-seq-undo-name.jpg)
![Undo 後。下段の既存5音に戻る](figures/group-paste-07-seq-same-undo.jpg)
![Redo 後。追加した2音と既存5音が青で表示される](figures/group-paste-08-seq-same-redo.jpg)
![Overwrite 後。下段には貼り付けた2音と後続2音](figures/group-paste-09-seq-same-overwrite.jpg)

### 別文書の Group 2

A の **Overwrite** のあと、Tree で B を開いた。B の上段には Control の1音、下段には試験前から5音がある。B の同じ空セルをクリックすると、**Edit** の Undo と Redo は灰色、Paste は有効。A でコピーした内容で **Edit > Paste > Merge** を実行した。Merge の右端には Ctrl+V が表示され、Overwrite の右端は空欄。

B の Merge を保存してから A に戻り、A の **Undo Insert Sequence** を実行した。A の下段は5音へ戻り、再び B を開くと B の Merge で追加した2音は残っていた。B で Undo すると B だけが貼り付け前の5音に戻った。その後 B の同じセルで **Overwrite** を実行した。

![初めて B の下段にフォーカスした Edit メニュー。Undo・Redo は灰色、Paste は有効](figures/group-paste-10-seq-other-edit.jpg)
![B の Edit > Paste。Merge は Ctrl+V 表示、Overwrite も有効](figures/group-paste-11-seq-other-modes.jpg)
![B の Merge 直後。下段に赤い2音が加わる](figures/group-paste-12-seq-other-merge.jpg)
![A に戻って A の Overwrite を Undo。下段の既存5音を復元](figures/group-paste-13-seq-back-to-source.jpg)
![A の Undo 後に再び開いた B。Merge で貼った2音が残る](figures/group-paste-14-seq-other-retained.jpg)
![B の Overwrite 直後。先頭付近の3音を置き換え、後続2音が残る](figures/group-paste-15-seq-other-overwrite.jpg)

### 保存された音符

| 条件 | Group 2 の変化 |
| --- | --- |
| A、B への Merge | `60@3072`、`64@3456` を追加。両時刻の異なる音高を含む既存の5音が残り、計7音 |
| A、B への Overwrite | 3072、3264、3456の既存音を消し、新しい2音を配置。後続の3648、3840の2音が残り、計4音 |
| A の Merge を Undo → Redo | 5音 → 7音。Redo 後の同時刻2音の RIFF 内の並びは初回 Merge と逆になった。音高、時刻、長さ、PChannel は一致 |
| A、B の Group 1 | A の2音、B の Control の1音をそれぞれ保持 |

`音高@クロック` は保存された MIDI 音高と位置。新しい2音の間隔は384クロックで、先頭音は第2小節頭の3072。長さ144とベロシティ100を保持し、PChannel は貼り付け先の3になった。下段をクリックしたピアノの音高に関係なく、コピー元の音高を使った。Overwrite の消去範囲は、この例では両端の3072と3456を含んだ。部分的に重なる長音での消去は追試に残る。

Project を閉じ、通常終了してから別プロセスで再度開いた。B の4音が青で戻り、赤い位置線は初期位置。空セルで Edit を開くと Undo、Redo は灰色、Paste は有効だった。A と B の `.sgp` は再起動前の採取バイトと一致した。

![別プロセスで B を開き、Overwrite の4音が青で復元された状態](figures/group-paste-16-seq-reloaded.jpg)
![再起動後に B の空セルで Edit。Undo と Redo は無効](figures/group-paste-17-seq-new-history.jpg)

## 2. Marker と Enter Switch Point

### 同じ文書の Group 1 から Group 2

A の `1: Marker` には上段の **Marker** が192と1152に、下段の **Enter Switch Point** が576にある。第1小節の上段をクリックし、Ctrl+A。Group 1 の全4小節が暗く表示され、両方の種類が選ばれた。右クリックの **Copy** でコピーした。Group 2 の第2小節頭の**下段**（x=372、y=221）をクリックし、同じ位置で右クリックした。Paste の **Merge** と **Overwrite** が有効。メニューの挿入項目は **Insert Enter Switch Point** と表示された。

Merge の直後、Group 2 に上下両種類の赤い矩形が現れた。下段に置いたポインターは、各コピーの種類を変えなかった。選択表示が消えると上段は青、下段は緑。Edit には **Undo Paste Marker(s)**、Undo 後は **Redo Paste Marker(s)**。Redo 後は貼り付けた位置が戻り、矩形は通常色に戻った。

![MarkerGroups の初期状態。Group 1 と Group 2 の各行に上下段がある](figures/group-paste-18-markers-initial.jpg)
![Group 1 で Ctrl+A。全4小節が暗く選択され、Copy が有効](figures/group-paste-19-markers-selected.jpg)
![Group 2 の下段の右クリック。Insert Enter Switch Point とすべての Paste モード](figures/group-paste-20-markers-context-paste.jpg)
![同じ文書の Merge。Group 2 の上下段に赤い選択矩形](figures/group-paste-21-markers-same-merge.jpg)
![A で Merge を実行した後の Undo Paste Marker(s)](figures/group-paste-22-markers-undo-name.jpg)
![同じ文書の Redo 後。上下段の通常色で復元](figures/group-paste-23-markers-redo.jpg)
![A の Overwrite 後。Group 2 に貼り付けた3件が残る](figures/group-paste-24-markers-same-overwrite.jpg)

### 別文書で Overwrite の前後を比較

B を開き、Group 2 の第2小節頭にフォーカスすると、Undo と Redo は灰色で Paste は有効。上段に比較用 Marker を、貼付け位置より前の2880（第1小節の末尾側）と後ろの6144（第3小節頭）へそれぞれ Insert で追加した。下段の第2小節頭へ **Edit > Paste > Merge** と **Overwrite** を順に試し、毎回保存した。各試行の間に Undo を挟んで基準状態へ戻した。

![初めて B を開いた時点の Edit。Undo と Redo は灰色、Paste は有効](figures/group-paste-25-marker-other-fresh-history.jpg)
![B の Group 2 に比較用の Marker を追加。Measure 3、Beat 1、Grid 1、Tick 0](figures/group-paste-26-marker-sentinel-properties.jpg)
![B に比較用 Marker を追加してから、Edit で Paste の選択肢を開く](figures/group-paste-27-marker-other-modes.jpg)
![B の Merge 後。第3小節頭の比較用 Marker が青で残る](figures/group-paste-28-marker-other-merge.jpg)
![B の全選択 Overwrite 後。手前の比較用 Marker は残り、第3小節頭の比較用 Marker は消える](figures/group-paste-29-marker-other-full-overwrite.jpg)
![B の Overwrite を Undo。消えた比較用 Marker と既存の上下段が戻る](figures/group-paste-30-marker-other-undo.jpg)
![B の Overwrite を Redo。手前と貼り付けた3件が通常色で残る](figures/group-paste-31-marker-other-redo.jpg)

| Group 2 の状態 | Marker（`play`、上段） | Enter Switch Point（`vals`、下段） |
| --- | --- | --- |
| A の初期値 | 3072、3264、3840 | 3264、3456、4032 |
| A に Merge | 3072、3264、3840、4224 | 3264、3456、3648、4032 |
| A に Overwrite | 3264、4224 | 3648 |
| B の比較用 Marker 追加後 | 2880、3072、3264、3840、6144 | 3264、3456、4032 |
| B に Merge | 2880、3072、3264、3840、4224、6144 | 3264、3456、3648、4032 |
| B に Overwrite | 2880、3264、4224 | 3648 |
| B の Overwrite を Undo → Redo | 比較用 Marker 追加後 → Overwrite 直後の値 | 比較用 Marker 追加後 → Overwrite 直後の値 |

値はクロック。Ctrl+A で全範囲を選んだ場合は、第2小節頭の3072を基準に、コピー元の192、576、1152をそれぞれ加えた位置に配置された。Merge で同種・同時刻の Marker が重なった3264では、保存ファイルには Marker が1件。別種の Enter Switch Point も3264に残った。Overwrite では貼り付けの基準位置3072の既存 Marker と、最後の貼り付け位置4224より後ろの6144の既存 Marker が消えた。グループを切り替えても A、B の Group 1 の Marker と Enter Switch Point は元のままだった。

### 単一選択で Overwrite

全範囲の Overwrite を Undo し、A の Group 1 の上段で192の Marker だけをクリックして Ctrl+C。B の Group 2 の下段にフォーカスし、上段に同種の既存 Marker がある3072と3840の2箇所で順に Overwrite を試すと、いずれもその位置の上段が赤くなり、保存したイベント値は直前と同一だった。

さらに上下段とも空の4608（x=420、y=221）で同じ操作をすると、Group 2 の上段に4608の Marker が1件増えた。元の192は加算されず、選んだセルに直接入った。2880、6144の Marker と他の上下段の既存イベントは残った。Ctrl+A でコピーした場合は選択範囲の先頭（0）が基準となり、単一選択では選んだイベントの位置が基準となった結果と整合する。

![A の上段から Marker を1件だけ選ぶ](figures/group-paste-32-marker-single-selected.jpg)
![B の既存 Marker と同じ位置に Overwrite。赤い矩形は上段](figures/group-paste-33-marker-single-overwrite-existing.jpg)
![B の第2小節第3拍の空セルへの Overwrite。上段に赤い矩形が1件増える](figures/group-paste-34-marker-single-empty.jpg)

Project を閉じて開き直した直後に A の Edit を開くと、Merge の結果を表示したまま Undo と Redo は無効。最後に Producer を通常終了し、別プロセスで B を開いた。4608の上段の矩形は青で、F11 の **Marker/Enter Switch Point Properties** に **Type Marker、Measure 2、Beat 3、Grid 1、Tick 0**。A、B の保存内容は再起動前と一致した。

![Project の再読込後の A。Group 2 に Merge 結果を表示し、Undo と Redo は無効](figures/group-paste-35-marker-a-reopened-history.jpg)
![別プロセスで B を再読込。Group 2 の4608に青い Marker が復元](figures/group-paste-36-marker-b-restarted.jpg)
![再読込した Marker の Properties。Type と4つの時刻欄](figures/group-paste-37-marker-restarted-properties.jpg)

## 証拠と終了状態

Marker の最初の保存採取では採取元が Sequence の作業フォルダーを指していた。検証用 Marker ファイルで採取し直し、初回の誤ったファイルを別フォルダーに移した。照合は正しいフォルダーから採取した31時点、各時点2文書を対象とする。再読込前後の SHA-256、初期入力、試した全 Paste モード、履歴で復元したイベント値を確認した。 [除外したファイルと再採取の対応](../../../work/original-gui/SEG-15-cross-group-paste/20261115T025610359Z/excluded-snapshots/reason.json) · [照合手順](../../../work/original-gui/SEG-15-cross-group-paste/20261115T025610359Z/audit.py) · [照合結果](../../../work/original-gui/SEG-15-cross-group-paste/20261115T025610359Z/audit.json)

最後に各 Project を閉じ、Producer が待機状態で応答する1プロセスであることを確認した。View のチェックは冒頭の4項目。 [終了時のプロセス](../../../work/original-gui/SEG-15-cross-group-paste/20261115T025610359Z/captures/203-final-process.json)

![検証後の空の作業領域。View は4項目だけオン](figures/group-paste-38-view-4-items.jpg)

異なる拍子の間での Sequence の貼り付けは、4/4 と 6/8 の両方向について時刻と消去端を照合した。Marker の部分範囲では、1小節と半小節の消去端を1クロック単位で照合した。複数トラックの同時選択は、同種の2本と Marker・Sequence の混在を比較した。 [異なる拍子の Sequence 貼り付け](seg-15-cross-meter-paste.md) · [Marker の部分範囲貼り付け](seg-15-marker-range-paste.md) · [複数トラックの同時選択と貼り付け](seg-15-multi-track-paste.md)
