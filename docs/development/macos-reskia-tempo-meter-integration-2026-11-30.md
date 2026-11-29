# 横Timelineの時刻・和声・参照イベントの統合試験

署名済みarm64展開候補 `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c` を再照合した。同じ候補のRelease CTest各159件と描画面の作成失敗・復旧は先行結果を引き継いだ。英語1280 pt・Retina 2倍で両方式ともAppKit窓を用い、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_APPKIT_RESKIA_FRAME` を旧方式で0、Reskiaで1にした。アプリのソースは今回の再試験で変更していない。[候補・CTest・強制失敗からの復旧](macos-reskia-auxiliary-integration-2026-11-29.md) · [前回の横Timeline試験](macos-reskia-wave-controls-integration-2026-11-30.md)

## 同拍内のTempoと拍子変更

`Tempo Study.pro` の `Tempo Boundary.sgp` を開き、同じ拍の96.50と120.00をCycle Temposで切り替えた。101.234を仮入力してEscで取り消し、111.75をTabで確定した。Undo後は同じセルのCycleで120.00に戻り、Redo後の保存では111.75になった。先頭のTimeSigは4/4→3/4の入力を取り消して4/4を確認し、再入力で確定した。Undoで4/4、Redoと別起動で3/4を確認した。通常トレースではTempo行とTimeSig行、ルーラー、メニューの背景・項目のReskiaからAppKitへの出力を個別に記録した。

| 保存段階 | 両方式のSGPのSHA-256 |
| --- | --- |
| `Tempo Boundary.sgp` の入力 | `274b9ae10a74828c59c057cb11b79f0430fabd3ff938d24c8f54986a784bf946` |
| Tempoだけを変更 | `398259e7d559177ca42c0597865855d0847b941afe0486656a19c2d3b1f57f29` |
| TempoとTimeSigを変更 | `3336f0b839ff3698106d711ae00bb71198594dd45030a9d3ee0e70bb66edec29` |

RIFFを独立に読み、6/8の境界が9,216→6,912 tickに移ったこと、96.50と111.75のTempoが4,141／4,142 tickに移ったこと、ノート・CC・Bandの対象チャンクが入力と一致することを確認した。別起動では同拍内のTempoを再度切り替え、111.75が2:3:302にあることを確認した。通常再生では48 kHzのCore Audioで実効111.75 BPM、ピーク0.0262394を両方式で得た。停止までの音声期限超過、外部コールバック欠落、ルーティング欠落は0件だった。保存済みコピーの0〜12,288 tickを別プロセスで書き出した48 kHz・16-bitステレオ402,801フレームのWAVは両方式・先行候補で全バイト一致した。SHA-256は `da239ff90b5292731182ae4558c2473da8b630be0bad95a5305374239afa0819`。[Tempoと拍子の先行受入](macos-reskia-timeline-timing-2026-11-29.md)

## グループ別TimeSigとスクロール

`Meter Study.pro` の `Meter Groups` で、編集位置9,408 tickのGroup 1の6/8・3分割とGroup 2の5/8・2分割をそれぞれ開いた。Clockルーラーを加えて水平スクロールし、両方式で始点10,361 tick、倍率0.375、編集位置9,408 tickを確認した。Projectと3つのSegmentのSHA-256は試験前後で一致した。試験のソースと比較素材は同じで、PChannelやトラックの属性は編集していない。

Tempo行の罫線4,528画素と選択面384画素は全画素一致した。TimeSigの選択面と罫線の比較範囲で、RGBの各成分の最大差はそれぞれ3と1だった。斜体のTempo文字とスクロール後のラベルには輪郭の画素差があった。画素の集計は `pixels.json`、操作結果は `verified.json` にある。

## Band・Chord・ChordMap・Signpost・Command

`S4 Integration.pro` の `Embedded.sgp` を両方式で開いた。ChordMap参照の選択をEscで閉じ、既存のChordmap1 Majorを保持した。SignpostのGroup FでCadenceを外し、Undoで復元してからRedoした。Chord名を `M` から `MA`、Grooveを80から78、Band名を `Harmony Signal` から `Harmony Signal Alt` に変更した。Band名はUndo／Redo、全変更は保存・別起動を照合した。各行と参照メニューのReskiaからAppKitへの出力を通常トレースで確認した。

入力SGPのSHA-256は `c7357e51ef503ddf87a02d91e8b89cc9cc846910912abc4232116ac8e741d655`。両方式の保存SGPと先行候補のSHA-256は `fafe52fbca5eac19e7a7e1274892c0b05f6378a2ce3bcb4d827b9cd2a697537e`。独立したRIFF照合で差分は `sgnp` のCadence、`crdb` のChord名、`cmnd` のGroove、`UNAM` のBand名に限られ、周辺文書も入力に一致した。横Timelineのセレクタ528画素は全画素が一致し、ChordMapの網掛けと各選択色の比較領域でRGB最大差は2〜3だった。文字とルーラーのアイコンには輪郭の差があった。別起動後の実機Core Audioは48 kHzで発音した。手動StopまでのDLSフレームはJUCE 39,616、Reskia 40,128、停止位置は3,572／3,588 tickだった。停止後ピークと音声処理の欠落は両方式で0。保存済みProjectの0〜6,144 tickを別に書き出した48 kHz・16-bitステレオのWAVは、両方式・先行候補で192,000フレーム、SHA-256 `bf04ac8c0e183243478bdfdecaa0195b90b5d3b1bcc0c35bd82300534847aceb` と一致した。[横の和声トラックの先行受入](macos-reskia-timeline-harmony-tracks-2026-11-29.md)

## Marker・Lyric・Muteと参照・曲線

| 素材 | 比較した通常操作 |
| --- | --- |
| `Event Track Study.pro` の `Segment1` | Markerの上段Grid 3と下段Beat 2、Lyricの「歌詞 A」を選んで表示した。Muteの折りたたみと再展開を比較し、選んだ拍を解除してUndoした。保存した `Segment1.sgp` は両方式とも入力SHA-256 `6be868fcc3c47b09cbd5cf2e9126fac141cd5e86db2bf8585f980259d6d44e72` と一致した。ProjectのRIFF差分はSegment1のファイル時刻欄だった。 |
| `Timed Event Proof.pro` の `Trigger Score` | Segment TriggerのChild PulseとSecondary、ScriptのCue Script、Routine Sound、At Time Stampを表示した。 |
| `Param Proof.pro` の `Velocity Arrangement` と `Case.pro` の `SfxAlarm` | Velocity Curveの両端0.25000／0.75000と、Echo WetDryMixの25.000／55.000を照合した。 |
| `S4 Integration.pro` の `External` | Style参照のRelative Style 4/4をPropertiesに表示した。 |

確認した各PropertiesのAX値と矩形は両方式で一致し、Reskia側ではイベント・曲線・選択のAppKitへの出力を通常トレースで確認した。閲覧した4ケースのProjectと資産、MuteをUndoしたケースの音楽文書は入力ハッシュと一致した。[時刻イベントと曲線の先行受入](macos-reskia-timeline-event-tracks-2026-11-29.md)

## Lyric本文の入力・空欄・通知

`Event Track Study.pro` の同じ拍にある2件をCycle Lyricsで切り替えた。1件目で本文の選択、キャレット移動、Escと「歌詞 A」の復元を確認した。2件目の `Lyric B` では空欄で確定してTabでフォーカスを移し、`Empty` の表示を採取した。空欄を保存してUndoすると入力SGPに戻った。2件目だけを `Lyric B Revised` に変更し、Undo／Redo・保存・別起動を照合した。Reskiaでは浮動Propertiesの本文・選択・キャレット・空欄のAppKitへの出力を記録した。本文・時刻欄のAX値と矩形は両方式で一致し、採取した12,240画素のうち選択時に965画素、空欄時に395画素に差があった。

独立したRIFF照合で第2項目の `lyrn` だけが変化し、論理tick 3,840、物理tick 3,840／3,841を保持した。両方式の保存SHA-256は空欄が `3f8871c6472f1595e1f32c007b4825d8f9760fefa8a32a1dc6294db29e9a7a5d`、確定後が `be6fdae4fc7fb017589a66ea0565ec6931ba80648d4397cb05a16740e9559b59`。別起動後の通常演奏で `Lyric B Revised` を3,841 tickで通知し、11,520 tick・7.5秒で自然終了した。両方式で実機Core Audioは48 kHz、DLS 360,000フレーム、ピーク0.148763、停止後ピークと音声処理の欠落は0。変更前後と両方式のWAV 4本は48 kHz・16-bitステレオ360,000フレーム、SHA-256 `01ccd743427bf7e2bf9cafe719ace6b4da13c8ee98889d132abd32839b152fb9` で全バイト一致した。[Lyric入力と通知の先行試験](macos-reskia-lyric-input-2026-11-29.md)

## 横Timelineの画面更新差を調べた診断

同じ候補で `Event Track Study.pro` の再生中に水平スクロール16回、Zoom In／Out計12回を実行し、ScreenCaptureKitの更新時刻と同時に7秒間のメインスレッドのスタックを採取した。採取の間隔は1 ms。スタック採取と描画時間ログを有効にした診断で、各方式1試行。スクロールのp95はJUCE 42.56 ms、Reskia 61.21 ms、ズームはJUCE 40.84 ms、Reskia 60.56 msだった。各28入力が反映され、11,520 tickで自然終了し、音声処理の期限超過・外部コールバック・ルーティングの欠落は0件だった。診断を入れない画面更新の比較は前回の記録を参照。[通常操作の比較計時](macos-reskia-wave-controls-integration-2026-11-30.md#横timelineの再生スクロールズーム)

| メインスレッドに現れた処理 | JUCEの採取回数 | Reskiaの採取回数 |
| --- | ---: | ---: |
| メインスレッド全体 | 5,870 | 5,932 |
| AppKitのバックビューの描画 | 378 | 859 |
| 横TimelineのCanvas描画 | 301 | 438 |
| Canvas内のReskia文字描画 | 0 | 70 |
| うち字形のアウトライン取得 | 0 | 12 |
| Canvas内のReskiaによる輪郭の塗りつぶし | 0 | 36 |
| `CGContextDrawImage` による画像提示 | 3 | 1 |

スタック上の包含回数で、親子の行には重複がある。Canvasを含むアプリ側の描画に加え、Canvasの外側のバックビュー描画にも方式差があった。画像を渡す関数自体に現れた回数は少なかった。AppKitから画面への提示待ちにはこの採取で見えない区間も含まれる。字形の取得だけで差を説明する根拠は得られなかったため、次はCanvas外の描画とAppKitへの引き渡し後を入力時刻に対応させる。[Reskiaでの字形と輪郭の処理](../../apps/desktop/src/appearance/ReskiaRaster.cpp#L356)

## 再実行と残件

証拠の場所は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-band-integration.33mKgR/band-narrow-next/wave-controls-next/tempo-groups-next/`。候補の場所は `app.path`、両素材と設定のハッシュは `materials.sha256` にある。`zsh run.zsh tempo reskia edit` と `juce edit`、両方式で `reopened` を実行し、続いて `zsh run.zsh meter reskia edit` と `juce edit` を実行する。`verify.py` は `verified.json` に保存値・グループ別の表示位置・実機再生を照合し、`offline.zsh` は両方式の書き出しを比較する。

診断は同階層の `latency-profile/` で `zsh run.zsh` を実行する。入力時刻と画面更新からの計時は `sampled-timing.json`、採取したスタックは各方式の `system-sample.txt`、関数ごとの集計は `python3 summarize-sample.py` の `sample-summary.json` にある。スタック採取を行った実行は通常経路の集計から外した。

和声トラックは同階層の `s4-tracks-next/` にある。`zsh run.zsh s4 reskia edit` と `juce edit`、両方式の `reopened` を実行する。保存と音声の検証は `verify.py` と `offline.zsh`、結果は `verified.json` と `offline.driver.log` にある。

Marker・Muteと参照・曲線は同階層の `events-next/` にある。`zsh run.zsh cues reskia` と同じ形式で、対象を `cues`、`references`、`parameter`、`echo`、`s4`、方式を `reskia`、`juce` として実行する。`project-differences.json` にMuteのUndoと保存後のProject差分を記録した。

Lyricは同階層の `lyric-next/` で `zsh lyric.zsh direct edit` と `legacy edit`、その後に両方式の `reopened` を実行する。`python3 verify.py materials/cues legacy direct` でRIFFと通常演奏を照合し、`python3 compare-lyric-wav.py materials/cues` でWAVを比較する。

今回のReskia側の通常12実行を加え、同じ候補の累計109実行で描画名202種類を観測した。`covered-routes.json` の観測範囲で暗黙のJUCE描画・合成は0件だった。候補 `816576df…` での縦表示のMusic Time／Clock Time・鍵盤追従・Page Turn、アプリ全対象面の統合受入、横・縦Timelineの画面更新時間差、異なる倍率の物理画面間の移動を引き継ぐ。既定切替は保留した。[移行計画と次の操作](../plans/macos-reskia-remaining-rendering-plan.md#進捗) · [残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
