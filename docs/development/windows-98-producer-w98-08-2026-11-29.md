# W98-08 Segmentの作成、トラック追加とグループ

2026-11-29 JST。Windows 98 SEのDirectMusic Producer 5.3.0.900を800×600 px・16ビット・96 DPI、本体最大化、Tree左固定で使用。ケース用のProject `C:\W98\W9808\TrackStudy\` を原版で新規作成した。作成開始時に既存のProjectや外部素材を読み込んでいない。[採取基準](windows-98-producer-w98-00-2026-11-29.md)

| 図ID | 操作と観測 |
| --- | --- |
| W98-08-010〜024、090 | New ProjectでTrackStudyを作り、New FileのSegmentで既定名を外してTracksMainを指定した。Segment Lengthの20小節を12に変更して確定。Add New TracksではBandからWaveまで17項目が一度に見えた。Endで最後のWave Trackへ移動したが、この800×600 pxの条件ではリストをスクロールする必要がなかった。Sequenceだけを選んで確定すると初期のTimeSig 4/4の下に空のSequenceが追加された。Sequence見出しの右クリックからAdd Track(s)に入れる。 |
| W98-08-030〜033、091 | Ctrl+クリックでGroove、Lyric、Tempoの離れた3行を選び、Escで取り消すとTimeSigとSequenceを保った。再度開き、LyricからShift+Downを2回使ってLyric、Marker、Muteを範囲選択。確定後の表示順はTimeSig、Sequence、Mute、Lyric、Marker。選択リスト上の順とストリップの順が異なる。 |
| W98-08-040〜046、092 | Sequence見出しでF11、Track Group Assignmentを選ぶ。Groupコンボは単一選択で、開くと縦スクロールバーが出る。Group 2を確定するとSequenceが末尾へ移る。同じパネルを開いたままMarker見出しを選ぶと1〜32のチェック欄が出る。2を追加すると見出しは `1-2: Marker`。Sequenceを展開して空のピアノロールとスクロールを採取した。 |
| W98-08-050〜053 | もう1件を既定名で作る。Segment LengthをEscで取り消してもSegment1が残り、Add New Tracksへ進む。そこでEscを押すとTimeSigだけになり、F11でLength 20 Barsを確認した。 |
| W98-08-060〜063 | FileのSaveで各文書を保存し、Save Project TrackStudyを選択した。原版を終了してWindowsを通常終了後、保存したProjectとSegment 2件を採取した。別起動でTracksMainを開くとストリップの並び、MarkerのGroup 1–2、SequenceのGroup 2と展開が復元された。再生と聴取は未確認。 |

保存RIFFのTracksMainは36,864 clocks。TimeSig、Mute、LyricはGroup 1、Markerはビットマスク3（Group 1と2）、Sequenceはビットマスク2（Group 2）。Segment1はTimeSigだけで61,440 clocks。次のW98-09には原版の終了前にTrackStudyフォルダー全体を複製した。停止後の検査でSGP 2件はW98-08の最終保存と一致し、終了後のW98-08の `TrackStudy.pro` とW98-09の複製版にはバイト差があった。W98-09には実際に使う3ファイルの入力ハッシュと複製版を保存した。[W98-08保存物SHA-256](../../local/evidence/win98-producer-screenshots/W98-08/2026-11-29/saved-files.sha256) · [RIFFのグループ値](../../local/evidence/win98-producer-screenshots/W98-08/2026-11-29/track-values.json)

## macOSで比較する箇所

WGUI-09-01のSegment作成、Length取消しから次の画面への遷移、追加一覧の項目と複数選択を比較する。WGUI-10-04で、原版の単一・複数グループ用Propertiesの入口、選択の変更直後の順序、トラック名のGroup表示と空のストリップを照合する。同じ2文書で明示保存と別起動を分け、トラックの並びと展開が復元される箇所を確認する。[Macの作成とLength](wgui-09-01-2026-11-20.md) · [Macの拍子とグループ](../plans/macos-windows-gui-followup-9ceedcdd-plan.md#wgui-10-timelineの表示と時間変換) · [旧Windows原版の作成](../../legacy/windows/docs/analysis/original-gui/seg-01-creation.md)

## 証拠と次の操作

原図29点、詳細3点、保存物3点。作業先 `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/W98-08/2026-11-29/` とCT2000X8の `archive/2026-11-29/scratch/win98-producer-screenshots/W98-08/2026-11-29/` をサイズ・SHA-256で照合した。[図索引](../../local/evidence/win98-producer-screenshots/W98-08/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-08/2026-11-29/archive.sha256)

次はW98-09。File → Close ProjectでW98-08を閉じ、 `C:\W98\W9809\TrackStudy\TrackStudy.pro` のTracksMainを開く。4/4とGroup 2のSequenceを基準図にして、Tempoトラックと第4小節の6/8を追加する。
