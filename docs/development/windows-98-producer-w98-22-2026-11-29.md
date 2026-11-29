# W98-22 2文書、復旧、イベント移動の追試

2026-11-29 JST。UTMのWindows 98 SE - Producer Trial、DirectMusic Producer 5.3.0.900、800×600 px・16ビット・96 DPI。通常の4つのViewを表示し、作業用 `C:\W98\W9822\QuickStart\QuickStart.pro` のheartlandとDemoMIDI.sgpを使用した。DemoMIDI.sgpはW98-19でインポートして保存した文書の複製。移動の追試は別の `C:\W98\W9822\Timed\QuickStart\QuickStart.pro` で、W98-12のProjectをフォルダー名と相対参照を保って複製した。[初期QuickStart](../../local/evidence/win98-producer-screenshots/W98-22/2026-11-29/quickstart-guest-before.sha256) · [W98-19](windows-98-producer-w98-19-2026-11-29.md) · [W98-12の複製元](../../local/evidence/win98-producer-screenshots/W98-22/2026-11-29/timed-quickstart-input.sha256)

| 図ID | 操作と観測 |
| --- | --- |
| W98-22-010〜014、091、092 | DemoMIDIを開き、続けてheartlandを開いてF11。heartlandが前面で8 Bars、Transportは137 BPM。DemoMIDI論理ノードを1回クリックすると、PropertiesはDemoMIDI・13 Bars、Transportは87 BPMに変わった。一方、タイトルとタイムラインはheartlandのまま。Windowのチェックはheartlandにあり、一覧の `2 Segment: DemoMIDI` を選ぶと前面のタイムラインも切り替わった。 |
| W98-22-020〜026、090 | File → Save DemoMIDI.sgp Asで読み取り専用のProducer CDを指す `D:\W9822LOCK.SGP` を指定すると、共通ダイアログが保存先へのアクセスを拒否した。OKで同じSave Asへ戻り、`C:\W98\W9822\QuickStart\Keep22.sgp` を指定するとTreeに別名のファイルが出た。Close ProjectでKeep22の変更保存を尋ねられ、Yesで閉じた。 |
| W98-22-030〜036 | Projectを閉じた状態で、このケースの `Heartlnd.stp` だけを `Heartlnd.HLD` へ退避。Projectとheartlandは警告ダイアログを表示せず開いた。Treeで退避したファイルが別種のアイコンになり、Stylesの小節1は `Empty`。Style Propertiesの候補はDemoStyleだけ。Escで一覧を閉じると空欄のままだった。 |
| W98-22-037〜046 | ファイル名を戻し、Producerを完全に終了して再起動。Treeに `Heartlnd.stp` が戻ったがStylesは `Empty` のまま。Style Propertiesで `QuickStart: Heartland 4/4` を明示選択するとStylesがHeartland、Tempoが137→112になり、Bandsに `Default1` と出た。Ctrl+Sで保存し、Projectを再読込するとHeartland、112 BPM、Bandsの `Default` を表示した。Keep22.sgpを開くと13小節のDemoMIDIとノートが復元された。 |
| W98-22-050〜056、081〜083 | Timed側のheartlandを最大化。Chordmapは小節1の割当で、後方のストリップは斜線。ドラッグを解放しても移らず、右クリックのInsertは無効、F11に時刻欄がない。Signpost Fは小節2から小節4へ移動し、Undoで小節2へ戻った。 |
| W98-22-057〜064 | Segment Triggerはラベルの左端付近から `accordion (Heartland)` を小節2→4へ移動。Undo後に小節5へドラッグ中、Escを押して解放すると小節2に残った。MuteのPChannel 2では元セルを押すと `X` が消え、右へドラッグして解放しても宛先に `X` は出なかった。Undoで元セルが復元された。 |
| W98-22-065〜070 | ScriptとLyricの `Cue12` はどちらも小節2→4へ移動した。元位置選択と移動中のポインター、確定位置、Undoで戻る位置を採取した。 |
| W98-22-071〜076、093 | ParameterのInGain曲線を選択すると青い塗りが赤になり、端点にハンドルが出た。選択後に曲線内部から右へドラッグすると破線枠と `Start -54.000, End -10.800` が出た。解放でカーブ全体が右へ移る。Undo後に再ドラッグしEscを押してから解放すると元位置を保持した。 |
| W98-22-077〜080、084〜086、094 | Parameterを折りたたみ、Markerの上段を小節3→5へ移動。下段は小節3に残る。Undoで重なる位置に戻った。Close Projectの保存確認でEscすると文書へ復帰し、再度Close ProjectでNo Allを押すと閉じた。 |

停止後にFATを読み取り専用で照合した。元のDemoMIDI.sgpとHeartlnd.stpのSHA-256は入力と一致。Keep22.sgpは15,680バイトの保存物として確認し、再指定後のheartland.sgpとQuickStart.proを同時に保管した。退避名 `.HLD` は残っていない。Timed側は元のW98-12とheartland.sgpを含む8素材が一致したが、QuickStart.proにはバイト差があった。この回では保存・復元と画面を確認した。[復旧側の保存物](../../local/evidence/win98-producer-screenshots/W98-22/2026-11-29/saved-files.sha256) · [Timed側の終了時SHA-256](../../local/evidence/win98-producer-screenshots/W98-22/2026-11-29/timed-quickstart-final.sha256)

## macOSで比較する箇所

- 同じテンポと長さの2文書で、Tree選択、前面の編集窓、Properties、Transportの対象を個別に記録する。Windowから前面を切り替え、保存先エラーで入力欄が再編集でき、再試行の保存物だけが追加されるか確認する。[Macの2文書と保存](reconstruction-gui-document-close-2026-11-12.md) · [WGUI-17-01](wgui-17-01-2026-11-21.md)
- Style参照欠落、Escによる候補取消し、候補の明示再指定を同じ順で比較する。再指定によるTempoとBandへの波及、画面に見える名前、別起動後の参照の値を記録する。[MacのS6](reconstruction-gui-s6-2026-11-12.md) · [Macの外部Style Track](reconstruction-gui-style-track-2026-11-12.md)
- 4/4、3〜5小節が見える横ズームで、Signpost・Trigger・Script・Lyricのドラッグ開始領域、Marker上下段の独立、Muteの押下確定、Chordmapの時刻固定を比較する。Parameterは選択と移動を分け、破線枠とdB値、Esc後に保持する始終点、Undoの対象を照合する。[MacのMarkerとMute](reconstruction-gui-marker-mute-2026-11-12.md) · [MacのParameter Control](reconstruction-gui-parameter-2026-11-12.md) · [WGUI-16-04](wgui-16-04-2026-11-21.md)

## 証拠と再開点

原図66点、詳細5点。CT2000X8へ161ファイルを収録し、サイズとSHA-256を照合した。各詳細の親画像と矩形は索引に記録した。[図索引](../../local/evidence/win98-producer-screenshots/W98-22/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-22/2026-11-29/archive.sha256)

続くW98-22-TでChord、Groove、Style、Band、Patternの移動を補った。W98-17-TのToolGraphとW98-21-SのStylePlayerも同じVMで採取した。[W98-22-T](windows-98-producer-w98-22-t-2026-11-29.md) · [W98-17-T](windows-98-producer-w98-17-t-2026-11-29.md) · [W98-21-S](windows-98-producer-w98-21-s-2026-11-29.md)
