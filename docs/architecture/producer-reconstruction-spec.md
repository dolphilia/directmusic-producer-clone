# Producer先行再構築の初期仕様（R0-01）

更新：2026-11-10。根拠IDは[参照基準](../reference/directmusic-producer-macos-baseline.md)に対応する。Oは原版観測の記述、Dは形式資料、Lは旧再構築実装、Iは本実装の補完。Windowsの新規実行を条件にしない。

## 画面状態と配置

| ID | 採る仕様 | 根拠 | 検査する状態 |
| --- | --- | --- | --- |
| F01 | 上からmenu、Standard Toolbar、Transport、Options、workspace、status。左にProject Tree、中央に内部文書窓 | B03・04 O/L、寸法I | 空Project、Segment選択、文書なし、resize |
| F02 | 原版寄りの薄灰色、立体枠、小さなtoolbar、英語ラベル。外側のtitle barはMac native | B03・05 O/L、色・font・間隔I | 通常・押下・選択・無効、Retina |
| F03 | Treeのdouble-clickで文書窓を開く。窓は文書sessionを参照し、閉じてもProjectから文書を削除しない | B04 O/L | 複数文書、close→reopen、active切替 |
| F04 | WindowのCascade、Tile、Close All。各窓のzoom/scroll/selectionは独立 | B04 O/L、寸法I | 2文書の選択・履歴・配置 |
| F05 | Propertiesは選択対象に追従する共通property sheet。文書名、時間、音高等を編集し、入力確定を一履歴にする | B05・06 O/L、Mac入力I | 選択切替、Enter、Escape、Tab、取消し |

初期設計値（I）：外枠1280×800 logical points、menu 24、toolbar 28×3、status 22、Tree幅220、Properties幅268。これらは原版の実測値ではない。基準画像はMac版の退行検査用にする。

## Commandとfocus

| 操作 | 共通commandの意味 | 根拠／Mac補完 |
| --- | --- | --- |
| New Project / Open Project / Save Project | Project所有の文書と参照を作成・保存。文書窓の開閉とは別 | B03・08 O/D/L |
| New / Open / Save File / Save As | active文書を対象にし、取消しでは現在状態を保持 | B03・06 O/L |
| Undo / Redo / Cut / Copy / Paste / Delete | focusのある文書・選択に配送。文字編集中は文字操作へ配送 | B04・06 O/L |
| Properties / F11 | 現在選択のproperty sheetを表示。menuからも起動可能 | B05 O、Mac key I |
| Space | 文字欄以外では停止中cursorから再生、再生中は即時Stop | B07 O、初期cursor=0はI |
| Play From Start | 指定primaryを開始位置から演奏 | B03・07 O/L |
| Stop Immediately / Stop at Boundary | 即時のNote Off／指定拍・小節等の境界で停止 | B07 O/D、未観測条件I |
| Ctrl系／Command系 | 同じcommandへ配送し、OS競合時はmenuと代替keyを残す | I |

未実装commandは無効にする。無効状態は作品が空なのか未対応なのかをtooltip等で区別し、成功したように表示しない。診断用操作は通常menuへ追加しない。

## 文書と保存

- ProjectはRIFF:JAZP、SegmentはDMSG、DLSは`DLS `。旧試験入力3件の無変更parse/encodeが一致すること（B08・D）。
- RIFFの順序、未知payload、奇数paddingを保持。`seqt`等の専用payloadは対象codecだけが解釈する（B08 L）。
- Producer文書sessionがRIFFを所有し、既知fieldだけを変更する。GUI・rendererはtyped viewを使い、別々の正本を持たない（I）。
- IOはfilesystem::path、文字はUTF-8／UTF-16LEを明示的に変換。GUIDは16byteの値。ホストのwchar_t／long／構造体配置でserializeしない（D/I）。
- 保存は同一ディレクトリの一意tempへ書込み・flush後に置換。成功後にsaved checkpointを更新。失敗・取消しで文書、dirty、旧保存物を保持（B08 L/I）。
- Save ProjectはProjectと変更した子文書を用意してから置換する。子文書の旧ファイルをProjectの確定まで保管し、置換に失敗した場合はディスク上の子文書を戻す。未保存の編集は再試行できる状態で保持する（I）。[S6の保存失敗と再試行](../development/reconstruction-gui-s6-2026-11-12.md)
- 文書のloadは一時状態で全検証してから採用。破損文書で現在の文書を失わない（L/I）。
- Projectの参照は元文字列を保持し、Mac上の解決先と分離。初期はProject相対参照と明示的な再指定から扱う（D/I）。
- 開けないProject参照はTreeに元のファイル名と `Unavailable` を表示する。項目を開くと理由が分かり、相対位置へ対象を戻してProjectを開き直すと通常の文書に戻る（I）。

Segment Trigger TrackのAudition (Design) Onlyは、Producer用`sgpo` DWORDのbit 0として設計用文書へ保存し、通常のPlay／Clocktimeの`trkx`とは分離する（D／L）。Producer内の演奏はPlay設定に従い、ヘッダーに斜線を表示する。模様の細部は原版オン画像が未観測のI。File→Runtime Save AsはSegmentのコピーから当該Trackを丸ごと除き、残る参照を出力先へ付け替えて`.sgt`へ保存する。既存Runtime Containerの埋め込みSegmentにも適用し、設計用のパス・dirty・保存済みファイルを変更しない。Runtime Save All Files、既定Runtimeフォルダーの変更UI、外部Reference Runtimeの一括変換、他Trackの入力とSequence等のヘッダーは別に照合する。[静的根拠・受入と未観測](../development/ui-fidelity-uif-07-240-2026-11-18.md)

## Segment、Sequence、Transport

- 保存時刻は768 clocks/quarter。内部計算は64bit、保存時は元field幅を検査（D/L）。
- Noteはlogical timeとsigned offsetを持ち、physical onset = logical + offset。表示・編集で両者を混同しない（B05 O/D）。
- viewはTempo→Time Sig→Sequence→Bands。groupや保存順をlabelの都合で変更しない。Part鍵盤は1操作1半音scroll（B05 O）。
- Tempoのdouble、拍子、音符のduration・velocity等は元の既知recordへ書き戻し、拡張bytesを保持（D/L）。
- 再生プランは非実時間側で作成し、イベントをsample位置へ変換。UI timerを発音時計にしない（I）。
- 同時刻の同一音符はNote Off→Note On。各発音に別のIDを与える。通常Stopは短いrelease、Panicは全発音を確実に止める（I）。
- 初期音源は内蔵の合成音とDLS内の既知PCM。Windows GM音源や原版と同じ音色の存在を仮定しない（I）。
- 文書窓を閉じることとprimary解除を区別。Projectを閉じる・アプリ終了する場合は再生と参照を安全に解放（B03・07 O/L、寿命管理I）。

### R3で具体化した規則

- Transport一覧の選択、実際に演奏している文書、編集窓を分ける。再生中に一覧を変更しても演奏元は維持し、次のPlayで選択先を採用する。Current Tempoは演奏中の文書、停止中は一覧の選択先から表示する（旧primary観測の記述O/L、Macでの寿命と表示I）。 Transitionの通常操作は再生中に有効で、停止中もSegmentを含むProjectでは右クリック／Shift+F10で設定を開ける。Project閉鎖後は設定も無効とする。[Transitionの閉鎖と2文書切替の照合](../development/ui-fidelity-uif-07-244-2026-11-18.md)
- Loopはseghのrepeat countだけ追加反復し、0のloopEndはSegment末尾とする。UINT32_MAXは無限。開始位置がloop後のoutroなら巻き戻さない。境界Stopの予定がloopで切られる場合はそのloop端で止める（D/L/I）。
- 途中開始・loop・再生中編集では、非実時間側で準備したcheckpointから音符・controller・sample phaseをchaseする。新planはblock境界で採用し、古いplanの寿命はgeneration acknowledgement後に非実時間側で解放する（I）。
- Tempo Modifierは演奏時の倍率を管理する。停止中のCurrent Tempo入力・上下ボタンは、選択したPrimary Segmentのカーソル位置で有効な既存のTempoイベント、または選択したMotifの所有Styleを編集する。再生中と編集対象のない状態は表示のみとし、Project閉鎖後は直前の値を保持する。メトロノームとカウントインの値、MIDI機器とCore Audio出力の選択はMacのアプリ設定に保存する。カウントイン中は楽曲、Play Cursor、文書への録音を待機させる。クリックは設定したPChannelの音声経路へ送り、Sequenceにイベントを追加しない（D／I）。[Transport Optionsの設定と検証](../development/reconstruction-gui-transport-options-2026-11-12.md) · [Current Tempoの入力と閉鎖後の照合](../development/ui-fidelity-uif-07-243-2026-11-18.md)
- Secondary枠のAfter Prepare Timeは、音声出力時計上の準備期限を過ぎた後に成立する境界を使う。BookmarksはPrimary、Secondaryの枠数・対象・試聴設定をJAZPのMac拡張に保存し、停止中に呼び戻す。SegmentはGUIDで参照し、MotifはStyleのGUIDとMotif名を使う（D／I）。[Bookmarksと準備時間の検証](../development/reconstruction-gui-bookmarks-2026-11-12.md)
- 制御トラックを持つ手動のControlling Segmentは、Primaryのレンダラーで共有パラメーターを提供する。開始フレームのCut Offは保持、Primaryの保持音の解放、Primaryと他枠の保持音の解放の3通り。解放後も各枠の時計と後続イベントは継続する。第2版のBookmarkに制御の有無とCut Offを記録する（D／I）。[Controlling SegmentとCut Offの検証](../development/reconstruction-gui-manual-control-2026-11-12.md)

- SecondaryはPrimaryの音楽境界で開始し、独立した再生状態と停止対象を持つ。Primaryが停止しても演奏中のSecondaryは継続する（L/I）。Transitionは同じsample clock上で旧Primary、任意のBridge、切替先を接続する（D/I）。テンポ・経路・境界条件の近似と検証は[実装記録](../development/reconstruction-r3-secondary-transition-2026-11-11.md)を参照する。

## R0の確認項目

1. RIFFの3入力の全bytes往復と、独立して作ったodd padding・未知chunkの往復。
2. truncate、過大size、過深nest、UTF-16 surrogate不正、UTF-8不正、IO失敗で正常状態を保持。
3. Tempo変化を含むtick→seconds/sample変換、同時刻順序、DLSのPCM・Region・loop bounds。
4. Debug／Releaseの実ソースbuild、最小Macウィンドウの表示・通常終了。
5. オフライン発音とCore Audio出力callback、Stop・再開を別々に確認。実音の検証範囲は実行記録へ残す。

R1以降の詳細な画面・propertyは、この基準を増補しながら実装する。資料が不足する箇所はIを選んで進め、基準作成だけを反復しない。

## R2の追補

一括音符編集、clipboard、CC曲線、拍子の途中変更、Propertiesのページとfocus、内蔵音源のcontroller対応については[R2記録の仕様・推定と検証](../development/reconstruction-r2-2026-11-11.md)を参照。保存する時刻・record拡張・未知chunkの保持規則は本書を維持する。

## R3のSMF変換

SMF0／1のPPQを768 clocksへ変換し、音符はnative Sequence、CC等はCurve、program／key pressureはraw MIDI recordへ置く。portをPChannelに含め、同じ16チャンネルへ無条件に重ねない。歌詞・SysEx等はMac独自の保持chunkからSMFへ戻し、実行未接続を説明する。source MIDIを編集正本に残してnativeと二重に更新する方式ではない。record拡張、rounding、MIDI Exportの範囲と未接続のCore MIDIは[SMF記録](../development/reconstruction-r3-midi-2026-11-11.md)を参照する。

## R4のDLS・PCM編集

- DLSはRIFFを正本とし、Instrument／Region／Waveをindexで選択する。sample設定はRegionに明示WSMPがあればそれを、なければWaveを使う。音域だけの編集でsample overrideを作らない（B10 L／D、Mac編集境界I）。
- DLS ConditionsはViewの独立した段から操作する。内蔵シンセはCore Audioの出力レート、登録した試聴先は設定したレートとDLS Levelを照会値に使う。DLS DesignerとSequence鍵盤用の試聴を準備するときに `cdl ` を評価し、偽または解決不能のRegionを無音にする。解決できない式と元のPCMはRIFFに保持する。試聴先は `View.settings` に保存する（O／D／I）。[実装と受入記録](../development/reconstruction-gui-dls-conditions-2026-11-12.md)
- 通常の再生では実際のCore Audio出力レート、範囲WAVでは指定レートを条件照会に使う。SegmentRef、Style／MotifとScriptの子演奏にも同じレートを渡す。条件を満たすRegionがなくてもDLSを割り当てたPChannelを保持して無音とする。評価は再生準備時に行い、条件式やPCMを書き換えない（D／I）。[TransportとWAVの照合](../development/reconstruction-r7-dls-transport-2026-11-12.md)
- Bandのcollection identity、PChannel、bank／programと時刻別割当を再生プランへ変換する。PCMはRegion間で共有し、試聴はPrimaryを差し替えない独立rendererへ渡す。未対応のmodulationは保持・通知する（L／I）。範囲と近似は[DLS記録](../development/reconstruction-r4-dls-2026-11-11.md)。
- PCM scaleは全interleaved channelを整数のままclipする。trimは半開sample frame範囲を保持し、既知のcue／labelled range・WSMP／SMPL loop・factを更新する。参照する全Regionの明示loopとWave pool offsetも同じcommandで補正する（旧Wave／DLS処理L、trim交差・clampとMac操作I）。
- Region追加・複製・削除とPCM編集は、それぞれ1つのDocument履歴とする。複製では既存Regionの形式・articulation・未知dataを保持し、削除では兄弟やpoolを変えない。既知metadataが不正・未対応ならPCMだけを採用しない。仕様・制限と保存物の照合は[PCM編集記録](../development/reconstruction-r4-pcm-2026-11-11.md)。
- PCM clipboardは選択範囲のinterleaved bytesとfmtを保持する。Cut／Deleteは選択部分を詰め、Pasteは同じ形式へ挿入する（旧契約L）。Waveの位置メタデータとDLS Regionの明示loopを補正し、pool cueと外部参照の有効範囲を検査してから文書へ適用する（I）。[PCM切り取り・貼り付けの実装記録](../development/reconstruction-r4-pcm-clipboard-2026-11-11.md)

全Wave機能や全articulationを完了したという意味ではない。R4以降の残作業は計画書と最新の実装記録を参照する。

### Wave文書・配置の追補

単独WAV importは新identityの作業文書を作り、元WAVを上書きしない。新規authoringはWVP、runtime名はWAV。左右別PCMを保持する。source WSMP／SMPLのsampler metadataと、Segment itemのloop・時刻・source offsetは別の所有物とする（B10 L／D、Macの作業copy I）。

新規配置はGUID参照とclock-time trackを使い、既存music-time trackは元の時刻単位を保つ。編集ではreserved／logical time・header拡張・未知dataを保持する。source trimでProject内の既存配置が範囲外になる場合は、WaveのDocument commandを採用する前に拒否する。Segment位置を別履歴で自動変更しない（L／I）。

Waveのrenderは同じscore voice pool・checkpoint・Transportを使い、seekでsource phaseを復元する。MIDI音符は送らない。独立試聴はPrimaryを差し替えない。Wave／DLSのPCM counterを別に数え、片方の発音を他方の成功にしない（I）。

audio exportは指定tick範囲のsingle passとし、Transport speed／count-in／repeatsを含めない。source PCMの範囲書出しと、mix後のstereo 16-bit exportを区別する。現在の容量・形式・flags・UI制限と検証は[Wave記録](../development/reconstruction-r4-wave-2026-11-11.md)。R4全体と統合S3の完了を意味しない。

Wave イベントの `waih` に保存した音量・ピッチ幅は、再生計画の準備時にイベントごとのオフセットへ変換する。同じ再生のループや Variation 切替と WAV 書き出しには同じ seed を使う。別の再生では新しい seed を選ぶ（D／I）。[Wave 範囲の実装記録](../development/reconstruction-r4-wave-ranges-2026-11-11.md)

`wath` の同期ビットを持つ Wave Track は、同じ再生インスタンス内の Track Groups と PChannel が一致する Pattern の Variation で発音を選ぶ。発音済みの Wave は配置の終端まで進む。StylePlayer は生成時の選択を `sply` に保存し、生成済み Sequence の再生と WAV へ渡す（D／I）。[Wave の Pattern 同期の記録](../development/reconstruction-r4-wave-pattern-sync-2026-11-11.md)

`waih` の無効化フラグに従い、ループや Primary 切替で発音済みの Wave を元の PCM 位置と AudioPath のまま継続する。元の出力が終わるまで計画を保持し、明示的な Stop／Panic で継続を終了する（D／I）。[Wave 継続の記録](../development/reconstruction-r4-wave-invalidation-2026-11-11.md)

Wave 文書の `wavh` またはイベントの `waih` にストリーミング指定があれば、準備時点の PCM を一時ファイルに固定する。ライブ再生の callback は共有ワーカーが先読みしたページを読み、PCM が未到着の間は無音で時刻を進める。WAV 書き出し側は PCM の到着を待ち、読込失敗時は出力を確定しない（D／I）。[Wave ストリーミングの記録](../development/reconstruction-r4-wave-streaming-2026-11-11.md)

### Bandの鍵盤範囲・移調とMIDIモニター

Bandの128鍵maskはDLS Regionの読込選択に使う。交差するRegionは全音域を利用する（D）。空maskが有効ならDLS割当は無音とする（I）。移調は新規Note Onに半音で適用し、対応Note Offは同じ音高を使う。原音符は保存し、SMFには演奏音高を出力する。入力録音・ThruのMIDI値は保持する。

内部モニターは停止カーソルまたは演奏位置のBandを追い、実PChannelで独立してDLS PCMを読む。プラン採用時はライブvoiceを消音して旧PCMへの参照を外し、callbackから旧プランを破棄しない。Panicでは停止中のカーソルを保持する。形式・近似・実機検証は[Bandモニターの記録](../development/reconstruction-r4-band-monitor-2026-11-11.md)を参照。

### 長時間の範囲書き出し

音声書き出しは保存先の確定時に不変のRIFF revisionを保持する。別スレッドで単一passを固定長ブロックに分け、出力全体をメモリに持たず、同じフォルダの一時ファイルに書く。flush後の公開と取消しのどちらを受理したかを一意に決め、公開時だけ保存先を原子的に置き換える。画面のTransportや後続の文書編集を妨げない。範囲、容量、検証は[長時間書き出しの記録](../development/reconstruction-r4-audio-export-2026-11-11.md)を参照する。

Wave stripの本体ドラッグは開始、右端ドラッグは長さを変更する。音源offset・参照・loopは保持する。Timeline上のSnapと既存trackの時間単位を分け、clock-timeの位置はTempoMapで換算する。末尾を越える配置はSegment長と同じ履歴で確定する。操作と検証は[Wave配置編集の記録](../development/reconstruction-r4-wave-strip-2026-11-11.md)を参照する。

Wave stripはPartごとにレーンを持つ。PartのPChannel・音量・Variation maskは既存RIFF内で編集し、イベントと未知の設定を保持する。イベントのclipboardは同じ時刻方式・経路・設定のPartに対してのみ開始時刻を差し替える。イベントと音源の所有を分け、参照を維持する。[Wave Partの記録](../development/reconstruction-r4-wave-parts-2026-11-11.md)に近似と検証を記す。

複数の Wave イベントは共通の tick 差分で移動できる。貼り付けは最も早い開始位置をカーソルに合わせ、元の単位でイベント間隔を保つ。Part とイベントの Variation マスクは RIFF に保存し、手動試聴の選択はアプリ内で保持する。Primary と書き出しは同じ選択を参照し、予約済みの Secondary と Transition は予約時の値を使う（D／I）。[Wave複数選択とVariationの記録](../development/reconstruction-r4-wave-selection-variation-2026-11-11.md)

自動選択は Segment の開始時に Part ごとのビットを確定する。ロックが非ゼロの場合は Segment 内で同じ番号の Part が共有する。選択履歴は `PERSIST_CONTROL` に従い Project セッション内で保持する。選択と PCM の解決は音声 callback の外で完了させ、ループ・seek・再生中のプラン更新は確定済みの選択を使う（D／I）。[Wave自動選択の記録](../development/reconstruction-r4-wave-auto-variations-2026-11-11.md)

### Style の所有と編集

Style の `DMST` は `part` を GUID で所有し、Pattern／Motif の `pref` が参照する。Pattern 複製では Part を共有し、独立化では新 GUID のコピーを作って選択中の参照だけを付け替える。Style と Motif の Band はそれぞれの `DMBD` を所有し、Segment の時刻付き Band と区別する。内部窓の編集・履歴・保存はすべて同じ Style 文書に適用する（D／L／I）。[Style 文書の実装記録](../development/reconstruction-r5-style-documents-2026-11-11.md)

Pattern／Motif のピアノロールは Part の拍子と分割、符号付き offset、C major における Music Value の音高を使う。移動と伸縮は Style 文書への単一の編集として反映する。Note Properties は音符の Variation 所属を変更し、Variation 選択表は Part の和声適合ワードを変更する。旧形式ワードの生値も編集できる（D／L／I）。[Pattern 編集の実装記録](../development/reconstruction-r5-pattern-roll-2026-11-11.md)

Pattern／Motif の試聴は Style の Part と Band を既存の音符・DLS 再生プランへ変換し、Secondary と同じ独立スロットで演奏する。各試聴は個別に停止でき、Motif は実行中の Primary の拍・小節へ予約できる。発音プランは開始時に確定し、リアルタイム callback は文書や DLS ファイルを読み直さない（I）。[Style 試聴の実装記録](../development/reconstruction-r5-style-audition-2026-11-11.md)

### Chord Track と和声

Segment の Chord Track は `LIST cord` のキーと時刻付き Chord を保持する。Timeline の挿入・移動と Properties の拍位置は、Chord Track と group を共有する Time Sig Track を優先する。Chord の各 Level が共有する SubChord は、その Level を編集した時点で分離する。既存の未知チャンクと延長レコードは RIFF 層で保持する（D／L／I）。[Chord Track の実装記録](../development/reconstruction-r5-chord-2026-11-11.md)

Hide from Chord Rhythm の Mac 編集用データは `LIST cord` の `crrh` に置く。先頭はリトルエンディアンの32ビットバージョン1で、後続は対象Chordの符号付き32ビットtick。移動は対象時刻を更新し、削除と全置換は対象を整理する。隠すChordがなくなるとチャンクを除く。[HideとUndoの照合記録](../development/ui-fidelity-uif-06-73-2026-11-16.md)

Chord/ScaleのFlatsはTimelineの拍ラベルと同じ表示状態を使い、ProjectとSegmentのパスに対応する既存のView設定に保存する。項目がなければSharps。Chord TrackのKeyはSGPの `crdh` から読み、それぞれを復元する。[別起動の照合記録](../development/ui-fidelity-uif-06-76-2026-11-16.md)

Properties の4組の鍵盤は、Chord の実際の構成音と Scale の pitch class を表示する。構成音の変更は選択した Level に適用し、Root の上下操作は全 Level の Chord Root と Scale Root を同じ半音数だけ動かす。ChordMap の Key と選択 Layer でも同じ鍵盤を使い、パレットのルートは固定する（D／L／I）。[Chord 鍵盤の実装・検証記録](../development/reconstruction-r5-chord-keyboard-2026-11-11.md)

Style 試聴を組み立てる際に、Primary の Group 1 の和声と PartRef の SubChord Level を参照する。変換は OS 非依存の音楽層で行い、ノートの論理グリッド時刻から和声を選ぶ。発音時刻はグリッドに符号付き offset を加えた値を使う。試聴は開始要求時に確定した和声で再生する（I）。[和声変換の仕様と確認範囲](../development/reconstruction-r5-chord-2026-11-11.md)

### ChordMap・SignPost とコード進行

ChordMap は24ルートのパレット、ID を持つ節点、拍数範囲と重みを持つ接続、SignPost とカデンツを保持する。SubChord データベースを共有する定義を編集すると、変更した参照だけを付け替える。グラフの Mac 座標は ID を使い `mcxy` に記録する（D／L／I）。[ChordMap の実装記録](../development/reconstruction-r5-chordmap-2026-11-11.md)

Segment の SignPost Track は `sgnp` に小節位置とグループ・カデンツを保存する。Compose Chords はマーカーと ChordMap のグループを結び付け、各指定小節に達する経路を seed に従って選ぶ。出力は同じ Track Groups の通常の Chord Track となり、既存の試聴がその和声を参照する（D／I）。[生成規則と検証範囲](../development/reconstruction-r5-chordmap-2026-11-11.md)

Chordmap行の最初の小節に `pftr/pfrf/stmp` の空参照を挿入し、Propertiesで選んだChordmapを `DMRF` に保存する。Compose ChordsはSignpost Trackとグループが重なる有効なChordmap Trackと、StyleまたはPatternを必要とする。候補の探索は保存された参照を基準に行い、前提不足では警告を表示する。生成を確定すると対象Segmentの履歴に1件加わる（O／D／I）。[原版画面・保存・再演奏との照合](../development/reconstruction-gui-compose-chords-2026-11-12.md)

### StylePlayer

StylePlayer は Shape またはテンプレートの Command から Groove と装飾を決め、Pattern、Variation、Chord を論理時刻で解決する。生成結果を通常の Sequence、Band、Chord、Command Track に固定する。Motif は別 Sequence と PChannel に展開する。入力文書は生成中に変更しない。再生成は `LIST sply` の規則版・seed・設定と所有文書参照を使う。Style と ChordMap のネイティブ参照も保存し、Transport は生成済み Sequence を再生する（D／I）。[StylePlayer の生成と検証](../development/reconstruction-r5-styleplayer-2026-11-11.md)

### Command Track

Timeline の Groove ストリップは Track Groups に対応する拍子で拍頭へ揃える。Command の Properties は `cmnd` の既知フィールドを変更し、既存レコードの拡張部と未知値を保持する。StylePlayer は Group 1 で Track Position が最小の Command Track をテンプレートとして使い、Groove と装飾を生成済み Sequence に反映する（D／L／I）。[Command Track の実装と検証](../development/reconstruction-r6-command-2026-11-11.md)

### Pattern Track

Segment内の `DMTK/DMPT` は1つの `pttn` を持ち、PartとPartRefはその内部にある。TimelineとTreeから開くPatternエディターは親Segmentの履歴・保存先を使う。再生準備では有効なTrackのPatternを小節長で反復展開し、Track Groups、Segmentのテンポ・和声・時刻付きBandを既存の演奏経路へ渡す（D／I）。[内蔵Patternの実装記録](../development/reconstruction-gui-embedded-pattern-2026-11-12.md)

### Style Track

Style ストリップはネイティブの `sttr/strf` で参照を保持する。再生準備は Style の Pattern と所有 Band を読み込み、callback は Pattern 境界で Track Groups に合う Control Secondary、Primary、所有 Segment の Command を順に参照する。Groove の変更は次の Pattern に反映し、装飾を一度選ぶ。イベントのフレームは所有 Segment の音楽時刻から得る。相対音符は発音時の和声を参照する。範囲 WAV は Pattern の選択履歴を進めてから書き出す（D／L／I）。[Style Track と共有 Command の実装記録](../development/reconstruction-r6-shared-command-2026-11-11.md)

Styleを割り当てると、同じ位置に有効なTempoレーンのイベントと同じグループのBandを用意する。既存イベントがあればその値を保持する。Bandのコピーは新しいGUIDを持ち、相対DLS参照はSegmentの保存先を基準に解決する。Macの拡張は、`strf` 内の `sban`（版1とSegment側のBand GUID）と `sttr` 内の `svrd`（版1、Enable、32 bit Seed）。FlagsのEnable PlayはStyle Trackの演奏への参加を切り替える（D／I）。[外部Styleの実装・照合](../development/reconstruction-gui-style-track-2026-11-12.md)

各Patternの音符の所属とPartRefのVariation Lockを再生前に準備する。callbackは固定Seedから始め、Pattern境界でPart Variationを更新し、ループの折り返しを越えて履歴を保持する。同期Waveには選択したVariationを渡す。参照に紐付くBandまたはStyle所有Bandを初期値とし、同じグループの後続Bandを物理時刻で適用する。保持中の音符は発音時に選んだサンプルを使い、チャンネルの定位・音量は更新に従う。範囲書き出しでは選択履歴とBandの状態を先頭から進める（D／I）。[反復・後続Bandの照合](../development/reconstruction-gui-style-repeat-2026-11-12.md)

### 共有拍子と演奏境界

Primary に専用の Time Signature Track がある場合はその拍子を使う。専用トラックがない場合、Control Secondary の有効な拍子、Primary の Style Track、既定の4/4を順に使う。演奏中の表示、メトロノーム、境界停止、手動起動は同じ時計から Grid／Beat／Measure を得る。SegmentRef は一致する専用の拍子がなければ、起動時に Track Groups に合う拍子へ従う。制御の切替時は待機中の参照の境界を求め直す（D／L／I）。[共有拍子と Next Grid の実装記録](../development/reconstruction-r6-shared-meter-2026-11-11.md)

Segment の `segh.dwResolution` を Boundary の正本とする。Secondary・Transition・SegmentRef の Default 起動は参照先の設定を解決し、Play Marker が指定されていれば参照元の Marker を先に調べる。SegmentRef の Segment End は Primary の最終パスの自然終了まで待機し、手動停止と別の Primary への切替で破棄する（D／L／I）。[Boundary設定と再生の記録](../development/reconstruction-segment-boundary-2026-11-11.md)

Align は元の拍や小節からの tick 差を参照先に移し、Valid Start と Enter Marker から進入位置を選ぶ。SegmentRef は所有 Segment の拍子、手動起動は有効な演奏時計から進入位置を解決する。Aligned Secondary は重なっている間、Primary 側のテンポに追従する（D／I）。[AlignとValid Startの記録](../development/reconstruction-segment-align-2026-11-11.md)

Segment Triggerの通常のSecondaryはImmediateでもPrimary側のテンポに追従する（O／L）。Primaryの自然終了後も最後の共有テンポを保持し、MIDI収録時計も同じテンポを使う（L）。Control Secondaryは制御側のテンポを使い、固定Clock TimeのSegmentは自身の物理時計を使う。[SSBird単独参照の再生と共有時計の修正](../development/ui-fidelity-uif-07-224-2026-11-18.md)

Segment Trigger TrackのUse Clocktimeは`trkx`の0x40として保存する（D／L）。保存イベントのtickを保持し、起動位置を文書のTempo Mapから物理時刻へ投影する（I）。PerformanceのTempo Modifierでその起動時刻を伸縮せず、起動後の通常Secondaryは共有テンポへ従う（L／I）。再生前に物理時刻用・音楽時刻用のTrigger索引を分ける。50%での先頭再生・保存後の再演奏は照合済み。原版の切替時変換と未照合のAlign条件は継続照合する。[Use Clocktimeの根拠・受入範囲](../development/ui-fidelity-uif-07-237-2026-11-18.md)

同じ参照グラフでのTempo Modifier変更時は、物理TriggerのwallFrameと起動済みの子の実際の進行を保持し、配送済みの物理参照を新しいTempo Mapから再起動しない（L／I）。親の拍待ちのClocktime要求は再生前に用意したTriggerの順序対応で新しいplanへ移す。起動後の子は新しい共有テンポへ従う。50→100%の起動前・起動後と音楽時刻の対照を両幅のGUI／MIDIで照合済み。Align待機中のライブ変更、入れ子Primary／Queue、参照グラフ編集との組合せは別に継続照合する。[演奏中のテンポ変更と保持](../development/ui-fidelity-uif-07-238-2026-11-18.md)

ClocktimeのSecondaryは、物理要求を受けた共有時計の拍内位置からAlignを解決し、Valid Startによる待機と進入位置を保持する（D／L／I）。固定50%／100%のAlign to Beat＋Time、待機と途中seekの回帰、両幅のGUI保存・別プロセス復元とMIDIを照合済み。Primaryは事前解決経路に残し、Align待機中のライブ変更・他のアンカー等は継続照合する。[ClocktimeとAlignの受入範囲](../development/ui-fidelity-uif-07-239-2026-11-18.md)

### AudioPath

Standalone と Segment 埋め込みの DMAP を同じエディターで扱う。PChannel ルートはポートとバッファの GUID を解決し、AudioPath を持つ演奏では未接続の PChannel を内部ミックスから外す。効果は保存順に評価し、Send の位置で分岐して Mix-in へ送る。Waves と Environmental Reverb は内部 DSP へ対応付ける。ディレイ領域はプラン公開前に確保し、範囲 WAV は効果履歴を作ってから書き出す（D／L／I）。[AudioPath の実装記録](../development/reconstruction-r6-audiopath-2026-11-11.md)

Echo は PanDelay オフの保存済み WetDryMix、Feedback、左右の遅延を対象バッファで処理する。左右の遅延領域は再生前に確保する。自然終了後はディレイに残った信号を出力し、明示的な Stop／Panic は遅延状態を消去する（D／L／I）。[Echo の実装と照合](../development/ui-fidelity-uif-07-110-2026-11-17.md)

合成音源の入力バスは `DSBC/bsid` の順序で保持する。モノ／ステレオの入力Bufferを編集できる。対応する左右の入力選択を効果処理前に適用し、モノの折り畳みとMix-inへのSendはバッファ側で処理する。標準Mono／Stereoの変更時はUser DefinedのBuffer GUIDへPChannelルートを移す。シンセのReverb／Chorus Sendバスと未知IDには既存のmono／stereo近似を適用する（D／I）。[バスの保存と演奏](../development/reconstruction-r7-audiopath-buses-2026-11-12.md)

### Marker と Lyric

Timeline は Play Marker、Enter、Lyric の行を編集し、ネイティブ Track に保存する。Primary の再生中に `Next Play Marker` を選ぶと、Group 1 の Play Marker が Transition／Secondary の開始境界となり、宛先の最初の有効な Enter を開始位置に使う。Lyric の論理時刻と配送フラグは保持し、callback では物理時刻に対応する音声フレームで通知位置を更新する。状態欄は演奏中の最新の歌詞を表示する（D／L／I）。[MarkerとLyricの実装記録](../development/reconstruction-r6-cues-2026-11-11.md)

### Mute Track

Mute ストリップは Track Groups の拍子で区切った PChannel ごとの拍を編集し、`mute` に時刻付きの消音・解除・再割当を保存する。Playback と WAV 書き出しは同じイベント計画を使う。グループが重なる新しいイベントに適用し、発音済みの Note Off は開始時の PChannel へ送る（D／L／I）。[Mute Trackの実装記録](../development/reconstruction-r6-mute-2026-11-11.md)

Remapは上下どちらの宛先にも適用する。音符の開始時に元のPChannelの割り当てを1回参照し、宛先のBandとDLSを使う。制御SegmentのRemapも同じ規則で処理する（O／D／I）。[上位PChannelへのRemap](../development/reconstruction-r7-mute-remap-2026-11-12.md)

同じPChannel内のドラッグは、始点と終点の拍をマウスを離したときにまとめて切り替える。同じ拍のクリックは1セルを切り替える。両端を1つの履歴とし、隣接する拍の共有境界に既存レコードがあれば拡張バイトを保持する。元の行の外で離した場合とEscは取消しとする（O／I）。[原版観測とMacの照合](../development/reconstruction-r7-gui-2026-11-12.md)

### Param Track

Parameter Control ストリップはネイティブの対象アドレスとカーブを保持する。組み込み Velocity Tool は Segment と AudioPath の各 ToolGraph から対象アドレスで解決し、演奏計画の生成時に対象 PChannel と Track Groups の Note On に作用する。DLS Region、MIDI 出力、WAV 書き出しは同じ変更後のベロシティを使う（D／L／I）。[Param Trackの実装記録](../development/reconstruction-r6-param-2026-11-11.md)

Echo の Parameter Control は PChannel・バッファ番号・クラス・同クラス内の番号で実際の AudioPath エフェクトを引き、Enable Play のトラックから WetDryMix と Feedback の曲線を準備する。Use Clocktime は文書のテンポマップで保存 tick を秒に変換し、再生時は物理時刻で進める。音楽時間は演奏位置を使う。重なりは開始が後の曲線を採用し、次の曲線まで値を保持する（D／I）。[原版の観測と重なりの近似](../development/ui-fidelity-uif-07-110-2026-11-17.md#echoの実装)

### Container と ToolGraph

Container の編集と RIFF 保持は `formats`、不変の文書スナップショットと参照解決は `project` が担当する。再生準備は、演奏対象と親 Segment の埋め込み Container、alias を開いた Container を近い順に探索し、必要な依存先だけを解決する。ToolGraph は Segment と AudioPath の順に評価し、各段の保存順で Velocity Tool を適用する。Tool の編集と Param Track の対象アドレスの更新は一つの文書編集として扱う（D／L／I）。[ContainerとToolGraphの実装記録](../development/reconstruction-r6-container-toolgraph-2026-11-11.md)

### Script

Script の Source と Container は DMSC 内で保存する。`project` の限定 VBScript 実行は変数、ルーチン、診断、再生操作列を扱う。画面は操作列の参照を現在の Project スナップショットで確認してから Transport に渡す。Primary と Secondary の再生インスタンスを識別し、該当する起動待ちまたは発音を停止する。手動実行と Script Track の Trace・診断は `Add-Ins > Message Window` の Project 共通の一覧に集め、時刻付き Lyric は Transport が表示する（D／L／I）。[Script DesignerとMessage Windowの照合](../development/reconstruction-gui-script-designer-2026-11-12.md)

Script Track は DMTK に物理・論理時刻、配送方法、Script 参照、ルーチン名を保持する。音声コールバックは物理時刻をもとに配送サンプルを検出し、アプリがルーチンを評価する。再生インスタンスは独立した変数を持ち、ループ中は状態を引き継ぐ。WAV 書き出しも同じ評価器と Renderer、SecondaryBank を使う。ワーカーは配送サンプルの直後に操作を適用し、選択範囲より前のルーチンを実行して状態を復元する。元の Segment の時間範囲を保ったまま、Primary の切替と Secondary の重ね合わせを出力する（D／L／I）。[Script Trackの実装記録](../development/reconstruction-r6-script-track-2026-11-11.md)

### SegmentRef

SegmentRef は物理・論理時刻と Segment／Motif のネイティブ参照を保持する。再生準備は参照先の文書スナップショットを解決し、循環や欠落を検出する。Secondary の Segment と Motif はサンプル単位に起動し、独立した音源と再生位置を持つ。Primary は同じ境界判定を使い、切替フレームで旧 Primary の音声と MIDI を止め、参照先の Start と時計に移る。起動済みの Secondary は切替をまたいで進む。WAV は選択した元 Segment の時間範囲で切替を再現する。Control Secondary の有効区間では、子の Tempo Track を同時再生中の音楽時刻に適用する。実時間の Wave 配置には PCM と同じ音声サンプルの時計を使う。制御側の Mute を一致する Track Groups／PChannel の新規発音に適用し、Note Off は発音時の宛先へ送る。Motif と演奏中の Pattern 試聴では、発音時に選んだ Chord Track と SubChord Level で Music Value を解決する（D／L／I）。[SegmentRefの実装記録](../development/reconstruction-r6-segment-ref-2026-11-11.md)・[Primary切替の実装記録](../development/reconstruction-r6-primary-ref-2026-11-11.md)・[共有テンポの実装記録](../development/reconstruction-r6-control-ref-2026-11-11.md)・[共有Muteの実装記録](../development/reconstruction-r6-shared-mute-2026-11-11.md)・[共有Chordの実装記録](../development/reconstruction-r6-shared-chord-2026-11-11.md)
