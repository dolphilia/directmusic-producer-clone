# W98-07 Segment Propertiesの4ページと保存

2026-11-29 JST。Windows 98 SEのDirectMusic Producer 5.3.0.900を、800×600 px・16ビット・96 DPIで最大化。読み取り専用CDからQuickStart一式を `C:\W98\W9807\QuickStart\` へ複製した。Treeからheartlandを開き、F11でSegment Propertiesを表示。全ページを同じ文書・停止中の条件で撮影した。[環境と採取方法](windows-98-producer-w98-00-2026-11-29.md) · [入力SHA-256](../../local/evidence/win98-producer-screenshots/W98-07/2026-11-29/quickstart-source.sha256)

| 図ID | 操作と観測 |
| --- | --- |
| W98-07-010〜029、090 | 初期のLengthは8 Bars、Startは1:1:1:0。Lengthを開いてMeasuresに0を入れると編集中は0が見え、Tabで1へ補正された。9を入力してEnterで9 Barsを確定し、StartのBarを上矢印で2へ変更した。Lengthを10へ変える別試行ではEscで閉じると9 BarsとStart 2:1:1:0を維持した。Tab順はName → Length → Bar → Beat → Grid → Tick → Track Group → Extend Primary TimeSig → タブ見出し。埋め込みAudioPathの無効なチェックは通過した。 |
| W98-07-030〜049、091 | Loopの初期Repeatは4。0へ下げるとMusic TimeとResetが無効、1で再度有効になり、Startは1:1:1:0、Endは10:1:1:0。InfiniteオンでRepeat欄が無効、オフで1を復元。有限・Music Time時のTab順ではInfiniteの次にClock Time Looping、Music Startの4欄、Music Endの4欄、Resetと移った。Clock Time Loopingを選ぶとミリ秒2欄が有効でMusic Timeは無効。Endを空欄にしてTabで `Please enter a positive integer.` が出た。閉じるとEndへフォーカスが戻り、Start 1000、End 5000を設定できた。 |
| W98-07-050〜064、092 | InfoのTab順はSubject → Author → Copyright → Versionの4欄 → Information → Edit GUID → タブ見出し。Subjectに `W98 Props` を入力。Edit GUIDを開くと現在値と無効なOK。短い `0F3B` のままEnterを押しても無効。Create New GUIDで別の値と有効なOKを表示した。Escで閉じ、開き直すと元のGUIDに戻った。 |
| W98-07-070〜083、093 | 素材の初期BoundaryはBarline。Start at next markerは有効、Use Segment's DefaultとAlignは無効。コンボに9項目を表示した。Align to BarlineではStart at next markerが無効、Alignの4択が有効になり、on any Barlineを選べた。BarlineのTab順はマーカー → 境界コンボ → Cut Off → Timing → タブ見出し。Align to Barlineでは境界コンボ → Cut Off → Align → Timing → タブ見出し。Win98のこのパネルではCut OffとTimingの全ラベルが画面内に収まった。 |
| W98-07-084〜089 | Treeのheartland.sgpのコンテキストメニューからSave。原版を終了してWindowsを通常終了し、停止VMから保存後のQuickStart一式を読み取り専用で採取した。別起動で同じheartlandを開き、9 Bars、Start 2:1:1:0、Repeat 1、Clock Time 1000／5000、Subject、Align to Barlineとon any Barlineを全ページで照合した。 |

保存後のSegmentの `segh` は長さ27,648、開始3,072、Repeat 1、物理ループ端は10,000,000／50,000,000（100 ns単位）。原版の保存したSubjectと元のGUIDをRIFF上でも確認した。Projectとheartland.sgpにバイト差が生じ、他の3ファイルはISO内の入力と一致した。演奏動作と音声出力は未確認。[保存後SHA-256](../../local/evidence/win98-producer-screenshots/W98-07/2026-11-29/quickstart-guest.sha256) · [保存したSegmentの値](../../local/evidence/win98-producer-screenshots/W98-07/2026-11-29/segment-values.json)

## macOSで比較する箇所

WGUI-09-01のLengthと補正・取消し、WGUI-12-01の時刻方式・欄の有効条件、既存のSegment Info／Boundaryの保存・別起動を比較する。Tab画像から有効な編集欄、チェック・ラジオのグループ、タブ見出しを追い、数値欄の選択とボタンの点描を区別する。Win98のBoundaryは下端まで読めるため、Cut Off／Timingの配置も比較に使う。[作成とLength](wgui-09-01-2026-11-20.md) · [WGUI-12の計画](../plans/macos-windows-gui-followup-9ceedcdd-plan.md#wgui-12-transportループreset) · [旧WindowsのTab順とGUID](../../legacy/windows/docs/analysis/original-gui/seg-10-info-keyboard.md) · [MacのSegment Properties](macos-reskia-segment-properties-2026-11-29.md)

## 証拠と次の操作

原図74点、詳細4点、参照配置を保った保存済みQuickStart一式。作業先は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/W98-07/2026-11-29/`。CT2000X8の `archive/2026-11-29/scratch/win98-producer-screenshots/W98-07/2026-11-29/` とサイズ・SHA-256を照合した。[図索引](../../local/evidence/win98-producer-screenshots/W98-07/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-07/2026-11-29/archive.sha256)

次はW98-08。Propertiesを閉じて作業コピーを閉じる。 `C:\W98\W9808\TrackStudy\` に専用Projectを作り、異なる長さのSegmentと単独・複数トラック追加、取消しを撮る。
