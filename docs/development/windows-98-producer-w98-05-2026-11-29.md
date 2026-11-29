# W98-05 新規、Open、Import、Save Asと閉鎖

2026-11-29 JST。Windows 98 SEのDirectMusic Producer 5.3.0.900を800×600 px・16ビット・96 DPI、本体最大化、Tree左固定で操作した。ケース専用に `C:\W98\W9805\UI98Cases\` を新規作成した。MIDIは接続した読み取り専用ISOの `D:\QuickStart\DemoMIDI.mid` を取り込んだ。[採取基準](windows-98-producer-w98-00-2026-11-29.md) · [MIDI入力SHA-256](../../local/evidence/win98-producer-screenshots/W98-05/2026-11-29/import-input.sha256)

| 図ID | 操作と観測 |
| --- | --- |
| W98-05-010〜015、090 | 未読込でFile → New。Create New File(s)はProjectを先頭で選択し、Use Default Namesがオン、Nameが無効。Project、Audiopath、Band、Chordmap、Container、DLS Collection、Script、Segment、Style、Toolgraph、Waveの順。既定名をオフにして空でOKを押すと「名前が必要」と出て作成されなかった。既定名オンで進むとNew Projectが `Project1` とMy Documents以下の場所を表示。名前とパスを変更し `UI98Cases` を作成した。 |
| W98-05-020〜026 | Project内のFile → NewでSegment、既定名オフ、`CaseTake` を指定。Segment Lengthの初期値は20 Measures。Clocktimeは無効、Extension barsは0。既定値でAdd New Tracksに進み、Sequence Trackを追加した。TimelineにTimeSigとSequenceを表示。 |
| W98-05-030〜035、091 | ファイル行のコンテキストメニューでSave CaseTake.sgpを実行し、Save Asで `CaseCopy.sgp` を作成。Save Asの既定フォルダーはUI98Cases、フィルターはSegment Files (*.sgp)。両方のファイル行が残り、開いているコピーの論理名はCaseTake、Transportのファイル名はCaseCopy.sgp。コピーから既存のCaseTake.sgpを指定すると、フルパス付きの上書き確認が出た。既定のNoを選び、戻ったSave AsをEscで閉じた。上書き確定による置換はこの回では行っていない。 |
| W98-05-040〜042、069 | FileのImportはMIDI、Wave、Wave Variation、IMAの4種。MIDIのダイアログのフィルターは `*.mid; *.smf; *.mff; *.rmi` の表示。DemoMIDI.midを開くとDemoMIDI.sgpが追加され、テンポ87、4/4、複数のSequenceにノートを表示。DemoMIDI.sgpを保存し、Projectの閉鎖とVM・原版の再起動後に同じSegmentの描画を確認した。 |
| W98-05-050〜056、092 | TreeのCaseCopy論理行をF2でDiscard98に変更してFile → Close Project。CaseCopy.sgpを対象にYes／Yes All／No／No All／Cancelを表示。Cancelで編集名とProjectを保持した。再度閉じてNoを選ぶとProjectが閉じた。Open ProjectのフィルターにはProject FilesとAll Files。元のProjectを開き直し、CaseCopy.sgpの論理名はCaseTakeに戻った。 |
| W98-05-060〜069 | 同じ論理名をSaved98へ変え、Close ProjectのYesで確定した。原版を終了し、Windowsを通常終了。ゲストディスクの読み取り専用検査でProjectとSGP 3件を保存し、SHA-256を取得した。別起動で同じProjectを開き、CaseCopy.sgpの論理名Saved98とTimeSig／Sequence、DemoMIDI.sgpのノートが復元された。 |

VM起動直後の初回起動では、Style DesignerとSegment DesignerでConductor初期化失敗の警告が出て、続けてDmusprodが異常終了した（063〜065）。警告を閉じ、遅れて描画されたWelcomeを閉じて、デスクトップが安定してから原版を起動すると警告なしで立ち上がった（066）。初期化に失敗した直接の原因は未確認。再起動試験ではデスクトップの安定を待ってから入力する。音声出力と聴取は扱っていない。

## macOSで比較する箇所

- **WGUI-09-01**。Project・ファイル種別と初期名の選択、無効な確定で入力画面へ戻る状態、Segment LengthとAdd Tracksへの遷移を照合する。[Macの作成ケース](wgui-09-01-2026-11-20.md)
- **WGUI-09-03・09-04**。File／Treeの起点と保存先、Save Asで元とコピーのファイル行、同名時の確認・既定ボタン、閉鎖対象のファイル名、取消し・破棄・保存後の読み直しを照合する。前面のSegmentとTree選択が異なる状態では、タイトル、Transport、保存対象をそれぞれ確認する。[WGUI作成・保存・参照](../plans/macos-windows-gui-followup-9ceedcdd-plan.md#wgui-09-作成保存参照) · [旧原版のSave AsとClose](../../legacy/windows/docs/analysis/original-gui/seg-13-save-as-close.md)

## 証拠と次の操作

原図39点、詳細3点、保存したProjectとSegment 3点。作業先 `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/W98-05/2026-11-29/` と、CT2000X8の `archive/2026-11-29/scratch/win98-producer-screenshots/W98-05/2026-11-29/` をサイズとSHA-256で照合した。[図索引](../../local/evidence/win98-producer-screenshots/W98-05/2026-11-29/figure-index.jsonl) · [保存物のSHA-256](../../local/evidence/win98-producer-screenshots/W98-05/2026-11-29/saved-files.sha256) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-05/2026-11-29/archive.sha256)

次はW98-06。ゲストに専用のQuickStartとUI98Casesを用意し、撮影前に全ファイルを複製元とSHA-256で照合した。 `C:\W98\W9806\QuickStart\QuickStart.pro` のDemoStyleから一覧の列と既定チェックを採る。Segment Length、新規作成、Properties、既定メニューの押下や無効表示はW98-05の条件も使う。
