# 原版 GUI の調査結果を macOS 版に反映する計画

2026-11-11作成、2026-11-12更新（日本時間）。[Mac先行再構築計画](directmusic-producer-macos-reconstruction-plan.md)のR1〜R6に対応する実装・照合工程とR7の統合試験。GUI-01〜07の記録は回帰の基準として保持する。現在の作業順と受入条件は[実施計画の索引](README.md)を参照する。

## 出発点と進め方

コミット `e48dba8d07ba373fe14b3741fbc44f5b54025c6b` が追加した調査索引・ケース記録のMarkdown 34件と画像457点を比較の入口にする。中心となる資料は、Windows 11のローカル環境で原版5.3.0.900の調査用コピーを操作した記録。以前の原版撮影と同梱HTML Helpの図も含まれる。出典と試行結果はケースごとに確認する。[原版GUI調査索引](../../legacy/windows/docs/analysis/original-gui/README.md)

画面の変更を、同じ文書を扱うR工程へ組み込む。たとえばSecondaryの右クリック設定はR3の共有時計と境界、DLS ConditionsはR4のRegion選択と試聴を使い、画面で確定した値が演奏に反映されるところまで受け入れる。確認済みの操作・保存・再演奏の記録を引き継ぎ、GUI-07では同じReleaseで一連の制作を通して、工程間の回帰を確認する。[先行再構築計画の実施順序](directmusic-producer-macos-reconstruction-plan.md#今後の実施順序)

C++20、JUCE 9、CMakeと既存の文書・音声基盤を使い、画面、操作で変わる状態、保存・再演奏の差を詰める。共通画面・Sequence・境界再生・Bandに続き、S3でDLSとWaveの制作・配置・別起動を照合した。R5ではStyle Designerの新規状態・一覧・選択連動と、Motifの3タブ・保存・重ね再生を照合した。内蔵Patternは作成・編集・保存・別起動・再演奏まで確認した。外部Style Trackは割り当て・取消し、Band／Tempo、固定Seedの別起動を照合した。Chord／ChordMap／SignpostとCompose Chordsは、警告・保存・別起動の和声変換まで照合した。Style Trackの反復Variationと後続Bandは、固定Seedのループ収録と範囲WAVで照合した。拡張エディターも、対応するR工程の実装を使って原版資料にある入口から保存・再演奏までを照合する。[進捗](#進捗) · [Styleと和声の受入手順](#styleと和声の受入手順)

| 根拠 | 採用の仕方 |
| --- | --- |
| **O** 原版の実操作・撮影・保存値 | 観測した入口、操作前後、選択・有効状態、保存値を採用する。操作の試行で状態が変化しなかった場合は、その条件と結果を記録する |
| **D** 同梱Helpの図・記述、形式・保存データ | 編集画面と操作候補、RIFF上の意味を設計に使う。動的な挙動の受入はMacの実測を付ける |
| **L／I** 旧再構築版、またはMac向けの判断 | 原版の観測が足りない箇所を補う。判断した挙動、理由、見直す条件を残す |

Windowsローカルの `work/original-gui/` にある撮影原本、ログ、保存ファイルの一部は参照リンクのみ。現在のcheckoutで読める画像・記録と同等の合成fixtureで進める。元データが使える場合は作業コピーを使い、前後のハッシュを記録する。原版観測の時刻表示やスクリーンショットは、その画面状態を照合するために使う。[参照基準](../reference/directmusic-producer-macos-baseline.md)

## GUI-01で見つけた差分

| 原版の具体例 | GUI-01採取時のMac版 | 作業 |
| --- | --- | --- |
| 新規Segmentは20小節。Lengthを取り消してもAdd New Tracksに進み、トラック追加も取り消すと4/4のTimeSig行だけが残る。[SEG-01](../../legacy/windows/docs/analysis/original-gui/seg-01-creation.md) · [取消し後の画面](../../legacy/windows/docs/analysis/original-gui/figures/seg-01-20-initial-segment.jpg) | 現行factoryは16小節でTempo・Time Sig・Sequence・Bandsを生成する。[DirectMusic形式の実装](../../modules/formats/src/directmusic.cpp) | GUI-02で通常の新規作成経路と取消しを原版に寄せ、既存Projectの再読込とSMF取込を回帰確認する |
| 展開したSequence Partの下にPBendとExpressionが別々のレーンとして表示され、曲線とResetに独立した操作がある。[SEG-08](../../legacy/windows/docs/analysis/original-gui/seg-08-cc-curves.md) · [2レーンの画面](../../legacy/windows/docs/analysis/original-gui/figures/cc-36-expression-lane.jpg) | PBend／Expressionの同時表示、CC要約、曲線とResetの保存・復元をReleaseで確認済み。[Mac照合](../development/reconstruction-gui-cc-2026-11-11.md) | 時刻欄の配置、ドラッグ中の表示、ノートとCCを含む貼付けの回帰をGUI-03で継続する |
| Segment Propertiesは浮動する4タブ。ツリーで別Segmentを選ぶと、編集中の窓と別にPropertiesとTransportの選択対象が切り替わる。[SEG-10](../../legacy/windows/docs/analysis/original-gui/seg-10-properties.md) · [別文書を選んだ画面](../../legacy/windows/docs/analysis/original-gui/figures/props-23-tree-target-segment2.jpg) | Mac版はSegment／Loop／Info／BoundaryとTrack用のページを右側のプロパティパネルに表示する。[Propertiesの実装](../../apps/desktop/src/editors/ProducerProperties.cpp) | GUI-02で浮動パネル、対象とフォーカスの切替、項目の有効条件を照合する。再生中の対象表示と次回再生の選択も試す |
| LoopタブはMusic TimeとClock Timeを切り替え、無効側の値も残す。3,000〜5,000 msの折り返しと保存値が記録されている。[SEG-12](../../legacy/windows/docs/analysis/original-gui/seg-12-loop-boundary.md) · [Clock Time入力の画面](../../legacy/windows/docs/analysis/original-gui/figures/loop-34-clock-range-committed.jpg) | Music TimeのループとAlignを検証済み。現行のSegment設定モデルは音楽時刻の端点を編集する。[Segment設定の実装](../../modules/formats/src/segment_edit.cpp) | GUI-04でClock Timeの文書・UI・再生をつなぎ、混在素材の観測範囲を明示する |

この表のMac欄は基準採取時の記録。実装後の結果は[進捗](#進捗)、次に扱う差は[残作業](#残作業)を参照する。

## 実施順序と受入

| 作業 | 根拠と対象 | 実装・受入条件 |
| --- | --- | --- |
| **GUI-01 比較条件と基準採取** | R0・R1・R2。原版の通常表示・全ツールバー表示、空の新規Project、Segment展開、2文書、Properties、停止・再生を基準にする。[初回観測](../../legacy/windows/docs/analysis/original-gui/pilot.md) · [ツールバー表示](../../legacy/windows/docs/analysis/original-gui/ui-01-view-toolbars.md) · [表示範囲と文書切替](../../legacy/windows/docs/analysis/original-gui/seg-02-03-viewport.md) | 同等の入力と状態を現行Mac Releaseで撮る。原版のケース・画像・環境とMacの撮影・操作を対応付け、差を作業IDに結ぶ。まず共通画面、選択・CC、Properties、Transportの差を確定する |
| **GUI-02 本体・作成・文書操作** | R1・R2。Viewのチェック、通常の2段ツールバー、Treeのファイル／論理ノード、MDIのTile／Cascade／最小化・復元、浮動Propertiesと4タブ、Lengthとトラック複数追加、起動後のProject復元。[作成](../../legacy/windows/docs/analysis/original-gui/seg-01-creation.md) · [MDI](../../legacy/windows/docs/analysis/original-gui/seg-02-mdi.md) · [Properties](../../legacy/windows/docs/analysis/original-gui/seg-10-properties.md) · [再読込](../../legacy/windows/docs/analysis/original-gui/seg-13-reopen.md) | 空Projectから20小節の新規作成、Length／追加の各取消し、観測された順序の17種トラック一覧と利用可否を照合する。2文書でTree・編集窓・Properties・Transportの対象を切り替え、F11と文字入力のフォーカスを確認する。InfoのVersionとGUIDダイアログは取消しと履歴を検査し、識別子変更の確定は参照整合性まで検証する。既存SegmentのLengthを開いて取り消し、先に変更したStart atを保持する。Bar・Beat・Grid・Tickの表示・入力を保存値と照合する。View・再オープン・表示状態はMacの設定に保存し、文書の無変更往復と区別する |
| **GUI-03 Timeline・Sequence・CC・時刻付き編集** | R2。トラックの選択色・開閉、鍵盤・縦横ズーム、PChannel 2／10、空セルとルーラーの違い、矩形選択、ノート端の操作、Merge／Overwrite、複数CCレーン、Tempoの同拍内選択、6/8とGrid。[ヘッダー](../../legacy/windows/docs/analysis/original-gui/seg-04-track-headers.md) · [選択](../../legacy/windows/docs/analysis/original-gui/seg-05-selection.md) · [履歴](../../legacy/windows/docs/analysis/original-gui/seg-05-clipboard-history.md) · [Part](../../legacy/windows/docs/analysis/original-gui/seg-06-sequence-parts.md) · [ノート操作](../../legacy/windows/docs/analysis/original-gui/seg-07-note-gestures.md) · [CC](../../legacy/windows/docs/analysis/original-gui/seg-08-cc-curves.md) · [Tempo／Time Sig](../../legacy/windows/docs/analysis/original-gui/seg-09-tempo-timesig.md) | ノートとCCを別々に選択でき、取消し・Undo／Redo・文書切替が作用する対象を一致させる。Overwriteで置き換わる範囲、logical timeとoffset、曲線・Resetの保存値を独立に確認する。Tempoは同じ拍の異なるtickをCycleで選べ、6/8と不均等なGridの位置を保存・再生で照合する。未成立のトラック並べ替えやドラッグは観測範囲を明示する |
| **GUI-04 Transportとループ** | R3。先頭／現在位置からの再生、Play Cursorと横追従、Elapsed／Offset、Music Time／Clock Time、Infinite、Stop at Boundary、Secondary・書き出しのツールバー。[再生・位置](../../legacy/windows/docs/analysis/original-gui/seg-11-transport-position.md) · [ループ](../../legacy/windows/docs/analysis/original-gui/seg-12-loop-boundary.md) · [Transport補助画面](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export.md) | 開始・自然終了・即時／境界停止で編集位置と演奏位置を照合し、Play Cursorの表示切替で演奏が変わらないことを確認する。両時間方式の端点と値の切替・保持、有限／無限、停止、保存復元を試す。原版で表示値と保存値が食い違った逆順端点は原本を保持し、Mac側の検証規則を明記する。Queue・Invalidation・共有時計は、境界・Stop・切替時の予約、保持音とSecondaryの挙動を音声で確認する。補助ツールバーは観測済みの空状態と、Helpに基づく操作を区別し、演奏を収録する出口と既存の範囲書き出しの違いを明示する |
| **GUI-05 Band・DLS・Wave・Style／和声** | R4・R5。Band子窓とPChannel割当、DLSのInstrument作成条件、Wave波形と範囲、StyleのPattern／MotifとBoundary、Chord／ChordMap／Signpost、SegmentのPattern／Style参照。[Band](../../legacy/windows/docs/analysis/original-gui/seg-09-band-editor.md) · [DLSとWave](../../legacy/windows/docs/analysis/original-gui/ui-07-dls-wave-instrument.md) · [Wave Track](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track.md) · [StyleとMotif](../../legacy/windows/docs/analysis/original-gui/ui-04-style-motif.md) · [Chord](../../legacy/windows/docs/analysis/original-gui/seg-14-chord.md) · [ChordMapとSignpost](../../legacy/windows/docs/analysis/original-gui/seg-14-chordmap-signpost.md) · [Pattern／Style Track](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-style.md) | 原版で観測された作成の依存条件、子窓の入口、割当・取消し、保存・再読込を再現し、DLS Regionの切替、Waveのループ／配置、Motifの試聴に反映する。Pattern Trackの内蔵PatternとStyle Trackの外部参照、Compose Chordsの前提とUndoは、資料に沿って対応できる範囲を定める。生成結果は既存のMac側の規則で再現できることを検査する |
| **GUI-06 イベントと拡張エディター** | R6。Groove・Lyricの拍セル、Marker／Enterの上下段、Mute／Remap、Parameter・Segment Trigger・Script Track、AudioPath、Script、Container、ToolGraph、Helpの入口。[Groove／Lyric](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md) · [Marker／Mute](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md) · [Parameter／Trigger／Script Track](../../legacy/windows/docs/analysis/original-gui/seg-14-control-triggers-script.md) · [AudioPath](../../legacy/windows/docs/analysis/original-gui/ui-08-audiopath-designer.md) · [Script](../../legacy/windows/docs/analysis/original-gui/ui-10-script-designer.md) · [Container](../../legacy/windows/docs/analysis/original-gui/ui-11-container.md) · [ToolGraph](../../legacy/windows/docs/analysis/original-gui/ui-12-toolgraph-designer.md) · [Help](../../legacy/windows/docs/analysis/original-gui/ui-14-help.md) | 同じ表示セルの切替、Markerの範囲操作、PChannel選択とRemapを、保存値と通知・発音で確認する。Helpが主な根拠の画面は、対応済みのルーティング・Tool・Script操作を図の入口と結び、未登録の対象・参照なし・取消しで状態を保持する。Helpは対応する説明を開いて元の編集へ戻れるようにする。Farm Demo／StylePlayerは利用可能なProjectで操作・依存を確認し、補助アプリ固有の残差を記録する。[補助アプリの資料](../../legacy/windows/docs/analysis/original-gui/ui-14-companion-apps.md) |
| **GUI-07 統合照合** | R7。GUI-02〜06をS1〜S6の既存シナリオに組み込む | GUI-02〜04の主要操作をReleaseで通し、代表ProjectでGUI-05〜06の参照・保存・再起動・再演奏を一巡する。各ケースの原版根拠、Macの実測結果、採用した近似・未対応の理由、再現手順を対応表にする |

## 残作業

以下は[先行再構築計画の第11節](directmusic-producer-macos-reconstruction-plan.md#11-次の具体的な作業と後続計画への接続)に沿った従来の作業と照合結果。同じ操作・入力状態・受入条件を満たす結果は[UIFでの比較](macos-original-gui-refinement-plan.md)の基準に使った。変更した経路とその影響先は再試験する。

### GUI-04の区切り

| 作業 | 原版資料から採る仕様とMacでの受入 |
| --- | --- |
| **演奏のWAV収録（検証済み）** | 原版撮影の左側に出力先・参照・開始／停止を配置する。Helpに沿って、開始時点から出力を記録し、手動停止で確定する。Macはまずアクティブな音声出力のミックスを収録する。PrimaryのSequenceとWave、途中から手動で重ねるSecondaryを含む素材で、開始前の無音、各音の時刻、フレーム数、演奏停止後の収録継続を確認する。ファイル書き込みはcallback外で行い、取消し・書き込み失敗時の既存ファイル保護と再試行を検証する。AudioPathのバッファ別FileOutputはGUI-06Bで照合した。[FileOutputの検証](../development/reconstruction-gui-file-output-2026-11-12.md) · [原版の全表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) · [収録条件](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export.md#wavemidi-export-toolbar) |
| **演奏のMIDI収録（検証済み）** | 右側を出力先指定→待機→演奏開始で収録→演奏停止で確定につなぐ。演奏中のTempo、拍子、Note On／Off、CCを持つSMFを独立に読み戻す。6/8の同じ素材で `Start at bar 1` と `Save lead-in measure` を比較し、後者の先頭に現在の拍子で1小節が入ることを検証する。WaveはMIDIイベントを生成しない。対象のMIDI経路とPChannel変換を明示し、無演奏の待機取消しと、停止時のNote Offを確認する。Style Trackの生成音とSegmentRefの内部Secondaryも、それぞれの開始・停止と発音をMIDIへ接続する。[開始位置のHelp図](../../legacy/windows/docs/analysis/original-gui/figures/ui13-export-help-midi-start.gif) |
| **GUI-04A 予約と自然終了** | Oの比較点は有限・Infiniteループと停止要求後の第3小節先頭への停止。DのSDKを基に、手動のPrimary Queueを既存の境界指定Transitionと照合する。有限ループ後の2件の予約順、Bridge、Infiniteでの待機とStop後の取消しをReleaseとSMFで確認済み。Segment TriggerのPrimary Queueは明示指定とDefaultを保存し、別起動のWAV・SMFで確認済み。Secondary QueueにはSDKの先行再生インスタンス指定が必要で、現在のSegment Trigger形式で利用できる範囲を記録した。複数の予約と別の切替が重なる場合の優先順はMacの判断として記す。[境界停止の原版撮影](../../legacy/windows/docs/analysis/original-gui/figures/loop-stop-barline-07.jpg) · [境界停止と未観測の遷移](../../legacy/windows/docs/analysis/original-gui/seg-12-loop-boundary.md) · [DirectX SDKの起動仕様](https://documentation.help/DirectMusic/idirectmusicperformance8playsegmentex.htm) · [手動Primary Queueの記録](../development/reconstruction-gui-primary-queue-2026-11-12.md) |
| **GUI-04B 保持音と共有時計（受入済み）** | ReleaseでS2の合成Projectを編集・保存し、別起動で再演奏した。変更前に予約したBeat開始／Bar停止は、Control Secondaryが3/8を引き継ぐ同じtickで実行した。Control終了時の時計の復帰、Primaryのみの停止、手動切替の3モードでの入れ子・Style・WaveとCC、Queueとループを確認した。演奏WAVと範囲書き出し、SMFと仮想Core MIDI、画面の時刻を照合した。[S2の受入記録](../development/reconstruction-gui-s2-2026-11-12.md) |
| **GUI-04C Transport補助表示・設定（照合済み）** | Synth Status、Output Status、メトロノームとMIDI/Performance Optionsを、停止・重奏・入力の各状態で照合した。[補助表示と試聴設定の受入](#補助表示と試聴設定の受入) |
| **GUI-04D Secondaryの試聴設定** | 既存の枠別開始・境界停止の上に、試聴オプションとBookmarkを接続する。GUI-04Bとは独立して進められる。[補助表示と試聴設定の受入](#補助表示と試聴設定の受入) |

### 補助表示と試聴設定の受入

UI01の全表示は上からStandard、Bookmarks、Transport Controls、Transport Options、Output Status、Secondary、Synth Status、Wave/MIDI Export、DLS Conditionsの9段。Macの従来の比較で確認した6段にOutput Status、Bookmarks、DLS Conditionsを接続した。段の順序と停止中の状態は原版撮影（O）、Output Statusの操作とSecondaryの詳細設定は同梱Help（D）を基準にする。[原版の全表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) · [Macの段数と再起動の検証](../development/reconstruction-gui-toolbar-density-2026-11-12.md)

| 作業 | Releaseで揃える結果 |
| --- | --- |
| **GUI-04C Synth Status（照合済み）** | Oの並びに沿ってCPUとVoicesの現在値・ピーク・ピーク時刻、Memory Use、Latency、Resetを表示する。BufferはLatencyの補足に移した。Releaseで停止→単音→重奏→停止→Reset→再演奏を通し、表示とcallbackの値を確認した。[Synth Statusの原版撮影](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-21-show-synth.jpg) · [計測範囲とMacの検証](../development/reconstruction-gui-synth-status-2026-11-12.md) |
| **GUI-04C Output Status（照合済み）** | PChannel 5・10の表示、単クリックのMute、ダブルクリックのSoloと解除をReleaseで確認した。保持音の消音とNote OffをWAV、SMF、仮想Core MIDIで照合した。演奏中のView切替、右クリックの改名と取消し、別起動での名前の復元、Projectと素材のハッシュ一致を確認した。[停止中の原版撮影](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) · [発音中のHelp図](../../legacy/windows/docs/analysis/original-gui/figures/ui13-transport-help-output.gif) · [Macの検証](../development/reconstruction-gui-output-status-2026-11-12.md) |
| **GUI-04C メトロノームとMIDI/Performance Options（照合済み）** | Releaseで6/8の6拍と、カウント終了からの発音・Play Cursor・録音を照合した。入出力なしと選択後、AudioPath、発音数の上限、設定の取消しと別起動を確認した。内蔵音源のクリックとCore Audioの出力レイテンシーを記録した。[設定のHelp図](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export.md#transport-options) · [Macの検証](../development/reconstruction-gui-transport-options-2026-11-12.md) |
| **GUI-04D SecondaryとBookmarks（照合済み）** | 空の4枠と開始ボタンの無効状態（O）を確認し、開始ボタンの右クリックから試聴設定（D）を開く。S2で音を区別できる2枠を使い、一方で設定を確定し他方で取り消す。Performance Boundary／Align、Controlling Segment、Cut Off、After Prepare Timeを既存の境界・共有時計・保持音に結び、予約した時刻と開始・停止をWAVまたはMIDIで照合する。元のSegment Boundaryと別枠の設定も検査する。次にBookmarksから対象文書と試聴設定を保存・呼び戻し、別起動で再演奏する。対象が欠落した場合は識別情報を保持し、再選択できることを確認する。枠設定の保存方法と呼び戻す範囲は、原版の資料で確認できた範囲とMacで決めた挙動を記録する。[Secondary設定のHelp図](../../legacy/windows/docs/analysis/original-gui/figures/ui13-transport-help-secondary-options.gif) · [枠別開始・停止のMac検証](../development/reconstruction-gui-secondary-toolbar-2026-11-12.md) |
| **GUI-05C DLS Conditions (Audition)（照合済み）** | 全表示の試聴先の選択と編集の入口（O）を照合する。S3のDLSで意味が確定できる条件を持つRegionを使い、試聴先の切替によって条件が真／偽となる場合の選択と鍵盤のPCMを確認する。利用可能な実素材がなければ、出典の分かる条件を持つ合成素材を使う。未知の条件は生データを保持し、試聴に影響する制限を表示する。取消し、保存・別起動、無変更保存で条件・PCMの保持を確認する。[原版の全表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) · [DLSエディターの原版調査](../../legacy/windows/docs/analysis/original-gui/ui-07-dls-wave-instrument.md) |

この区切りは、各段をViewから表示し、実データに対して確定・取消し・復元を確認した時点で受け入れる。演奏中の変更は既存のS2、条件付きDLSの試聴は既存のS3へつなぎ、別起動の再演奏を行う。原版資料が画面だけの場合は、Macで決めた操作と検証条件を実装記録に添える。

GUI-07の全表示では、通常→Synth追加→全表示→通常を同じProjectで撮る。9段を上から対応付け、幅1280 ptと最小幅900 ptで入口と無効状態、必要な折り返しや横スクロールを確認する。Tree、PChannel 10の展開、最初に見える小節、選択とフォーカスを切替前後で照合し、終了後の別起動でViewと文書表示を確認する。[原版の表示切替](../../legacy/windows/docs/analysis/original-gui/ui-01-view-toolbars.md) · [Macの従来の比較](../development/reconstruction-gui-toolbar-density-2026-11-12.md)

### 共通画面と文書操作の追加照合

専用エディターにも波及する表示と保存の差をここで扱う。GUI-04Cは境界再生と独立して進められる。Output StatusとBookmarksはTransportの操作を、DLS ConditionsはDLS試聴を確認できる段階で全表示の照合へ加える。原版の全表示画像は段の配置と入口を判断する根拠に使う。

| 作業 | 比較点とMacでの受入 |
| --- | --- |
| **GUI-02A 共通画面の密度と操作状態（現行の段を照合済み）** | 3 PartのうちPChannel 10を開き、同じ表示範囲・ズーム・最大化状態で、通常→Synth追加→全表示→通常を撮る。Standardの新規・開く・保存・整列、TransportのPrimary選択・再生・録音・テンポを、原版の並びとアイコンを基に整える。ツールチップとアクセシビリティ名を保ち、無効時も操作の意味が分かるようにする。TreeとTimelineの境界、Status Barの時刻欄と、狭い窓での行送りを確認する。小節の横位置、選択、開いたPartを表示切替の前後で維持し、再起動後にViewを復元する。Bookmarks・Output Status・DLS Conditionsは機能がつながった時点で全表示に加える。[原版の表示切替と画像](../../legacy/windows/docs/analysis/original-gui/ui-01-view-toolbars.md) · [子窓とPartを揃えたMacの採取結果](../development/reconstruction-gui-toolbar-density-2026-11-12.md) |
| **GUI-03A Timelineの選択と操作中の表示（照合済み）** | PBend／Expressionを持つ複数Partで、ルーラーと各ストリップの小節・拍線、空セルと範囲の選択、選択したヘッダーとイベント、編集位置とPlay Cursorを照合する。縮小と横スクロール後も同じ小節線と入力位置が揃うか確認する。音符の中央・両端とCCハンドルは、同じ位置で通常→ホバー→ドラッグ→確定／Escを撮る。確定した編集は1回のUndoで戻し、Escでは保存対象の値と履歴を保持する。トラック境界のリサイズ・並べ替えは、原版で成立した操作と試行だけの操作を区別して、実装する挙動を記録する。[PBendとExpressionの原版画面](../../legacy/windows/docs/analysis/original-gui/figures/cc-36-expression-lane.jpg) · [ヘッダー](../../legacy/windows/docs/analysis/original-gui/seg-04-track-headers.md) · [ノート操作](../../legacy/windows/docs/analysis/original-gui/seg-07-note-gestures.md) · [Macの採取・保存値](../development/reconstruction-gui-timeline-gestures-2026-11-12.md) |
| **GUI-02B 2文書の操作対象とSave As／Close（照合済み）** | SEG-05／10／13と複合ケースSEG-15を、識別できる音を持つ2本のSegmentでつなぐ。Aを再生しながらBのツリーノードを選び、アクティブな編集窓・Properties・進行中の演奏・次回のPrimaryを記録する。BのTimelineとPropertiesの文字欄にそれぞれフォーカスを置き、Cut／Paste／Undoと再生キーがどこに作用するか確認する。埋め込みと外部参照を持つ作業コピーで、別名保存・上書き取消し・編集後の保存／破棄／取消しを通す。編集窓、Project、アプリのCloseごとに確認対象を検査し、取消しでは値・履歴、別名保存ではコピー元のSHA-256と新しい参照先を検査する。別起動で参照を解決し、同じ音を再演奏する。Save Asと閉じる分岐はMacの仕様を記録する。[2文書と履歴](../../legacy/windows/docs/analysis/original-gui/seg-05-clipboard-history.md) · [原版の再読込と追試範囲](../../legacy/windows/docs/analysis/original-gui/seg-13-reopen.md) · [Macの再起動・無変更保存の記録](../development/reconstruction-gui-properties-reopen-2026-11-11.md) · [2文書・保存・参照の検証](../development/reconstruction-gui-document-close-2026-11-12.md) |

### 専用エディターと統合の比較順

| 作業 | 最初に閉じる操作と照合 |
| --- | --- |
| **GUI-05A Bandの入口と一覧（照合済み）** | 観測が揃う埋め込みBand0から始める。Partの楽器欄とBands行の両方から同じ所有者付きの子窓を開き、閉じると入口に対応したPartまたはBands行に戻ることを確認する。現行の1列の一覧をPCh#／PCh Name／Instrument／Oct／Trans／Priorityの列に寄せ、右のPan／Volume格子の番号・選択と連動させる。Add/Remove PChannelsで1・2・10を指定し、確定と取消し、未割当の灰色表示、Organ 1・RoomとDLS選択の取消しを照合する。既存のDLS鍵盤範囲編集は引き続き操作できるようにする。[Band調査](../../legacy/windows/docs/analysis/original-gui/seg-09-band-editor.md) · [追加ダイアログ](../../legacy/windows/docs/analysis/original-gui/figures/timed-78-band-pchannels-ready.jpg) · [保存後の子窓](../../legacy/windows/docs/analysis/original-gui/figures/timed-94-restored-band.jpg) · [Macの操作・保存値の記録](../development/reconstruction-gui-band-editor-2026-11-12.md) |
| **GUI-05B Bandの保存と演奏（照合済み）** | 埋め込みBand0のPan R29／Vol 92、PChannel 0・1・9、論理2304・実2303を読み戻し、別起動でOrgan 1・Roomと格子、親の打楽器鍵盤を確認した。外部DLS参照のあるSegmentとStyleを保存し、別起動後に参照ファイルから再生・試聴した。Band0の実時刻での発音切替と左右のレベルを96,000 framesのWAVで照合した。[親の選択と保存値](../../legacy/windows/docs/analysis/original-gui/seg-09-band-editor.md) · [別起動で復元した原版の鍵盤](../../legacy/windows/docs/analysis/original-gui/figures/timed-98-room-in-parent.jpg) · [Macの保存・演奏結果](../development/reconstruction-gui-band-playback-2026-11-12.md) |
| **GUI-05C DLS・Wave（S3受入済み）** | 空Collectionからの取込み、Region編集、Band割当、Wave文書への変換と配置を同じProjectで行い、S3の保存・別起動・WAVを照合済み。Wave TrackのPart／Layer、Variation、無名行への配置・取消し・縦移動も照合済み。項目の4タブ、End／Length固定、欠落した項目のOpen Waveを確認した。Treeからの配置と参照先変更を保存・別起動・再演奏まで確認した。時刻欄とLoopのSamplesを接続し、両時間方式の保存値と再演奏を確認した。[Wave時刻欄とS3の統合照合](../development/reconstruction-gui-wave-time-s3-2026-11-12.md) · [DLSの原版撮影](../../legacy/windows/docs/analysis/original-gui/ui-07-dls-wave-instrument.md) · [MacのS3検証](../development/reconstruction-gui-dls-wave-s3-2026-11-12.md) · [Wave Trackの画面と保存](../development/reconstruction-gui-wave-layers-2026-11-12.md) |
| **GUI-05D Style DesignerとMotif（照合済み）** | Pattern表・Motif一覧・Treeの連動に続き、Motif／Loop／Boundaryの3タブ、確定・取消し・保存・別起動、所有BandとStyle Bandでの試聴、Primaryに重ねた発音と個別停止をReleaseとWAVで確認した。[Motifの照合](../development/reconstruction-gui-motif-properties-2026-11-12.md)[MacのStyle Designer](../development/reconstruction-gui-style-designer-2026-11-12.md) · [Motifの原版撮影](../../legacy/windows/docs/analysis/original-gui/ui-04-style-motif.md) · [受入手順](#styleと和声の受入手順) |
| **GUI-05E Pattern／Style TrackとCompose Chords（R5-01〜03／S4）** | DのSSBird相当の内蔵PatternとQuickStart相当のStyle参照で、編集先、`Empty`からの参照指定・取消し、Seed、Band／Tempoへの反映を比較する。参照元Styleを変更した場合とSegmentへ取り込んだBandを変更した場合を試し、保存先と演奏を照合する。Compose ChordsはOのChordMap割当済みでStyle／Patternがない警告を再現し、既存Chordと履歴を保持する。Group Fと対応するSignpostを用意した成功例は、生成・Undo／Redo・別起動を検証し、生成規則をIとして記録する。[Pattern／StyleのHelpと保存値](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-style.md) · [原版の警告](../../legacy/windows/docs/analysis/original-gui/figures/harm-77-compose-map-only.jpg) |
| **GUI-06A 時刻付きトラック（R6-01／S5）** | 同じSegmentでGroove、Lyric、Marker、Muteの画面と保存値、別起動後の再演奏を照合済み。Help図に基づくParameter Controlの追加と曲線を照合済み。Segment TriggerとScript Trackの参照・時刻・別起動と発音も照合済み。S5の統合で再確認する。[Marker・Muteと4トラックの検証](../development/reconstruction-gui-marker-mute-2026-11-12.md) · [4トラックの操作と受入](#gui-06aの受入手順) |
| **GUI-06B AudioPath DesignerとFileOutput（R6-02／S5・S6、照合済み）** | Dの4列とEffect Palette、Buffer選択、Effect挿入・順序・取消し、Send先の変更を照合した。保存した2つのFileOutputから同じ長さの独立WAVを収録し、別起動の発音とミックスを照合した。S5で参照・Scriptと組み合わせ、R7で経路と収録を再確認する。[AudioPath Designerの検証](../development/reconstruction-gui-audiopath-designer-2026-11-12.md) · [FileOutputの検証](../development/reconstruction-gui-file-output-2026-11-12.md) |
| **GUI-06C ContainerとToolGraph（R6-03／S5・S6）** | ContainerのTreeから設計時リンクと実行用の格納区分を確認できるようにし、ToolGraphのPChannelと処理順を表で編集できるようにする。対応する参照・Toolを先に保存して別起動で実行し、欠落・未登録のケースを同じProjectの作業コピーで試す。[ケースごとの受入](#gui-06cと06dの受入手順) |
| **GUI-06D Script Designer・Message Window・Help（R6-04／S5・S6）** | 保存したScript ContentとToolGraphを使い、Source・Routines・Variablesから編集・実行し、Add-InsのMessage Windowで結果を確認する。HelpのContentsを独立窓で開いて元の編集へ戻る。S5・S6を同じReleaseで通す。[ケースごとの受入](#gui-06cと06dの受入手順) |
| **GUI-07 同じ操作列での統合** | S1〜S6ごとに原版ケース・画像、Macの入力と手順、保存値、演奏、残差を結ぶ。通常のウィンドウ幅と狭い幅で、空／選択／無効／取消し／復元の該当状態を撮る。共通画面と境界再生の代表ケースを同じReleaseで再実行し、専用エディターを経由した操作でも保存と再演奏が成立することを確認する。原版側で試行が成立しなかった操作は当時の条件を記し、Mac側の仕様を検証する。[調査の状態と追試項目](../../legacy/windows/docs/analysis/original-gui/README.md#原版での再調査が残る項目) |

### GUI-05Cの次の区切り（Wave項目と参照配置）

画面と操作の根拠は同梱Help（D）。FarmGameの6組はClock Timeの配置・Wave参照・PCM長を確認する資料（D）として使う。Mac側は既存のS3のToneとPart／LayerのChime・Pulseを作業コピーにし、元のWaveと配置の設定を区別して照合する。[Wave TrackとFarmGameの調査](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track.md)

| 順 | 作業 | Releaseでの受入 |
| --- | --- | --- |
| 1 | **Waveタブとロック（基本編集を照合済み）**。Timelineで選んだ項目のPropertiesにWave／Loop／Performance／Variationsを揃える。Waveでは参照先、Start／End／Length、Source、Offset ByとSamplesを表示し、End固定とLength固定を接続する。[WaveタブのHelp図](../../legacy/windows/docs/analysis/original-gui/figures/wave-help-05-item-wave-tab.gif) | S3のToneは0.500〜0.600秒の初期配置から試す。End固定でStartを0.520秒に動かすとEndは0.600秒、Lengthは0.080秒。続いてLength固定でStartを0.540秒に動かすとEndは0.620秒。Clock Timeの保存値と48 kHzのWAV上の区間を独立に確認する。Music Timeの作業コピーでも拍位置と保存tickを確認し、逆順・無効入力や取消しで保存値と履歴を保持する |
| 2 | **Loop・Performance・Variations（基本編集を照合済み）**。Loopの有効状態とStart／End／Length・Samples、Length固定を接続する。PerformanceのAttenuation、Fine Tune、ランダム範囲、継続条件、Belongs Toのうち既存形式と再生基盤で対応する項目を結ぶ。Variationsは1〜32を選択できるようにする。[LoopのHelp図](../../legacy/windows/docs/analysis/original-gui/figures/wave-help-06-item-loop-tab.gif) · [Performance](../../legacy/windows/docs/analysis/original-gui/figures/wave-help-07-item-performance-tab.gif) · [Variations](../../legacy/windows/docs/analysis/original-gui/figures/wave-help-08-item-variations-tab.gif) | Toneのループ80〜229は終端を含み150 samples。ループ編集前後と無効時を比較し、Wave文書のPCM・ループ設定が保たれることを確認する。音量・音程とVariation選択を保存し、別起動で対応するWAVとCore Audio callbackを照合する。Undo／Redoは確定した項目だけに作用し、無効なVariationでは保存値が変わらないことを確認する。未確認の継続条件は採った規則と検証範囲を記録する |
| 3 | **Treeからの配置とOpen Wave（照合済み）**。独立したWaveのファイル行・子ノードから、対象Part／Layerと時刻に配置する。[挿入と参照候補の記述](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track.md#trackpartlayer-の表示と操作) | ChimeとPulseを使い、名前付き行と無名行への配置、対象外へのドロップ、取消し、配置からのOpen Waveを確認する。別起動後に時刻・Layer・Variation・GUIDを確認する。欠落時は読込警告に加え、欠落GUIDを持つ配置からのOpen Waveで警告と保存済み参照の保持を確認済み。 |
| 4 | **参照先の変更（照合済み）**。Waveタブで参照先を選び、ApplyとRevertを既存の配置に接続した。 | 8 kHz・1秒のChimeから16 kHz・0.5秒のPulseへ変更し、Source、10 msのOffset換算、取消し、Undo／Redo、別起動の発音を確認した。短いWaveへの変更はOffsetが範囲外なら拒否し、保存値を保持した。 |
| 5 | **時刻欄とS3の再検証（受入済み）**。Music TimeのBar／Beat／Grid／Tick、Clock Timeの時刻表示、Loopの時刻とSamplesの相互編集を接続した。 | 空CollectionからDLSとWaveを作り、Treeから両時間方式のTrackへ配置した。時刻と参照先を編集して保存し、別起動の無変更適用で100 ns値・サンプル位置を保持した。WAV全体とCore Audio callbackを照合した。[Wave時刻欄とS3の統合照合](../development/reconstruction-gui-wave-time-s3-2026-11-12.md) |

### Styleと和声の受入手順

S4で使った和声・演奏の確認結果を引き継ぎ、原版の画面からたどれる制作経路を次の順で照合する。撮影のHeartlandやProject2を使えない場合は、撮影にある初期値と参照構造を合成入力で揃える。MotifのCut Off下端、Pattern／Styleの編集結果とCompose Chords成功時は原版調査で未確認。形式とHelpを参照し、Mac側で決めた規則と測定結果を記録する。[原版UI04](../../legacy/windows/docs/analysis/original-gui/ui-04-style-motif.md) · [Pattern／Style Trackの調査](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-style.md)

| 順 | 原版資料から取る比較状態 | Mac Releaseで次へ進む条件 |
| --- | --- | --- |
| 1 | **GUI-05D MotifのProperties（O・照合済み）**。Treeのaccordionから開く。Motifは1小節・Variationリセットがオン・先頭から開始。LoopはRepeats 0・Infiniteオフで端点と全区間リセットが無効。BoundaryはBeat・Quick Responseオン・Alignが無効。[Motif](../../legacy/windows/docs/analysis/original-gui/figures/style-archive-06-motif-tab.jpg) · [Loop](../../legacy/windows/docs/analysis/original-gui/figures/style-archive-07-loop-tab.jpg) · [Boundary](../../legacy/windows/docs/analysis/original-gui/figures/style-archive-08-boundary-tab.jpg) | Treeから対象を開き、別Motifを選んだときにPropertiesの対象が追従する。拍子に従うBar／Beat／Grid／Tick、RepeatとInfiniteの有効条件、Boundary切替を試す。変更と取消しを1回ずつ行い、Undo／Redo、別起動のMotif設定、変更対象外のPatternとBandの保存値を確認する |
| 2 | **GUI-05D Motifの再演奏（照合済み）**。所有Bandを持つMotifと持たないMotifを使う。原版撮影のBeatは開始位置のUI比較に使う。[MotifのTreeメニュー](../../legacy/windows/docs/analysis/original-gui/figures/style-archive-05-motif-menu.jpg) | 識別できる音色をStyleとMotifのBandに割り当て、保存後に単独試聴とPrimaryへの重ね再生を行う。指定Beatでの開始、Start Timeと有限ループの音符、Motifの個別停止後のPrimaryの継続をPCMまたはSMFと画面で照合する |
| 3 | **GUI-05E 内蔵Patternと外部Style（D）**。SSBird相当の内蔵PatternとQuickStart相当のStyle参照、Empty、Seed Variationsを比較する。[調査素材とHelp](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-style.md) | Segment内のPatternは新規作成と既存入力、保存先、別起動、時刻付きBandでの再演奏を確認済み。[内蔵Patternの記録](../development/reconstruction-gui-embedded-pattern-2026-11-12.md)。外部Styleは設定・取消し、Band／Tempoの取込み、別々の編集、固定Seedの保存・別起動と生成順を確認済み。Flags、反復ごとのPart Variationと同じ参照区間の後続Bandは手順5で照合した。[外部Styleの記録](../development/reconstruction-gui-style-track-2026-11-12.md) |
| 4 | **GUI-05E Chord／ChordMap／SignpostとCompose Chords（O／D・照合済み）**。拍セルのChord／Scale、空のChordMap参照、Group FとCadence、ChordMapのみのCompose Chords警告を使う。[Chord鍵盤](../../legacy/windows/docs/analysis/original-gui/seg-14-chord.md) · [ChordMapとSignpost](../../legacy/windows/docs/analysis/original-gui/seg-14-chordmap-signpost.md) | 鍵盤での和音設定、ChordMapへの参照とFのSignpostを保存した。前提不足の警告と履歴を照合し、内蔵Patternと外部Styleの2入力で生成、Undo／Redo、別起動後のChordと和声変換を確認した。[検証記録](../development/reconstruction-gui-compose-chords-2026-11-12.md) |
| 5 | **Style Trackの反復・後続Band（D／I・照合済み）**。Seed VariationsとFlagsの位置、同じPatternを反復したときのPart Variation、Style参照後に置いたSegment Bandを扱う。[Pattern／Styleの調査とHelp図](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-style.md) · [SDKのSeed設定](https://documentation.help/DirectMusic/guidseedvariations.htm) | Enable PlayとSeedを保存し、2回の折り返しを含むVariation順を別起動のPCMで確認した。後続Bandと保持音、範囲WAVを照合した。原版の実機追試を要する保存・Flagsの差はGUI-07の対応表へ記録する。[照合結果](../development/reconstruction-gui-style-repeat-2026-11-12.md) |

和声の照合では、`stmp` だけを持つ空の `pfrf`、第2小節先頭の `^F`（保存値 `0x8020`）、同小節第2拍の既存Chordを持つProject2相当の入力を使う。ChordMap割り当ての取消し、割り当て済みでPattern／Styleがない警告の順に確認し、どちらも保存値とUndo履歴が変化しないことを検査する。成功例ではFの節点を追加し、同じChordMapとSignpostで内蔵Patternと外部Styleを個別に試す。第2拍の既存Chordを含む生成前後の差、Undo／Redo、再起動後の相対音符の発音を記録する。[Project2の画面・保存値](../../legacy/windows/docs/analysis/original-gui/seg-14-chordmap-signpost.md#保存と別起動)

### S4を同じProjectで通す

Releaseで受入済み。保存7ファイルとPrimaryの先頭960,000 framesが別起動前後で一致した。[S4の統合受入](../development/reconstruction-gui-s4-2026-11-12.md)

作業コピー1件に、2つのPatternがPartを共有するStyle、所有Band付きのMotif、ChordMap、内蔵Patternを持つSegmentと同じStyleを参照するSegmentを揃える。既存のS4、Motif、Compose Chordsの合成素材を基にする。PrimaryとMotifは左右に定位させ、和声で変わる音高を識別できるDLS音源を使う。[共有Partの検証](../development/reconstruction-r5-pattern-roll-2026-11-11.md) · [Motifの検証](../development/reconstruction-gui-motif-properties-2026-11-12.md) · [Compose Chordsの検証](../development/reconstruction-gui-compose-chords-2026-11-12.md)

1. **編集先を確認する。** Style Designerの上下の一覧とTreeで選択を切り替える。Motifの3タブでStart、有限ループ、Beat境界を編集する。共有Partの編集を2つのPatternで確認してから複製側を独立化し、VariationとGrooveを変更する。内蔵Patternも編集し、保存時に内蔵Patternは親Segment、外部StyleのPartはStyle文書へ入ることを確かめる。変更していないPartとBandは保存値を比較する。[Style Designerの原版画面](../../legacy/windows/docs/analysis/original-gui/figures/style-archive-03-heartland.jpg) · [Motifの3タブ](../../legacy/windows/docs/analysis/original-gui/ui-04-style-motif.md)
2. **編集結果を生成と試聴につなぐ。** 同じChordMapとSignpostから両SegmentのChordを生成し、変更したPatternと和声が演奏に反映されることを確かめる。StylePlayerでも編集済みStyleを固定Seedで生成し、変更したGrooveで選ばれるPatternとVariationの音符を確認する。Primary上でMotifを予約し、次のBeatでの開始、ループ中の発音、個別Stop後にPrimaryが続くことを演奏WAVまたはSMFで確かめる。[ChordMapとSignpostの観測](../../legacy/windows/docs/analysis/original-gui/seg-14-chordmap-signpost.md) · [StylePlayerの資料](../../legacy/windows/docs/analysis/original-gui/ui-14-companion-apps.md#styleplayer)
3. **別プロセスで再演奏する。** Projectを保存して閉じ、別起動でPart参照、Motif設定、Chord、Seedを読み戻す。固定条件での生成音符とPrimaryのWAVを初回と比較する。Motifの再演奏では実際の予約位置を記録し、対応するBeatと個別Stop後の左右の発音を照合する。個別検証済みの警告や全設定の試験結果は前節を参照する。

### GUI-06Aの受入手順

SEG-14の4トラックは、同じSegmentへの追加から保存・別起動まで原版で観測されている。4/4・768 PPQで始まり第4小節から6/8になる合成Segmentを作業コピーにし、第2小節で下表の操作を通す。もう1本のSegmentを同じProjectに置き、Propertiesの対象と編集履歴が意図した文書に作用することも確認する。4トラックの編集と別起動を同じProjectで照合済み。従来のRelease記録は生成・通知・消音の回帰に使う。[GrooveとLyricの記録](../development/reconstruction-gui-groove-lyric-2026-11-12.md) · [Marker・Muteと4トラックの検証](../development/reconstruction-gui-marker-mute-2026-11-12.md) · [原版の別起動画面](../../legacy/windows/docs/analysis/original-gui/figures/evt-75-four-tracks-reopened.jpg) · [現行Timeline](../../apps/desktop/src/editors/Timeline.cpp) · [Commandの検証](../development/reconstruction-r6-command-2026-11-11.md) · [MarkerとLyricの検証](../development/reconstruction-r6-cues-2026-11-11.md) · [Muteの検証](../development/reconstruction-r6-mute-2026-11-11.md)

| 順 | 原版で観測した状態（O） | Macでの実装と受入 |
| --- | --- | --- |
| 1 | **Groove（照合済み）**。空の小節はInsertが有効。Fill、Level 3、±1、Sequential from Firstの確定後は `Fill (2-4) [Seq]`。同じ小節の第4拍でもInsertは無効でDeleteが有効。[Properties](../../legacy/windows/docs/analysis/original-gui/figures/evt-19-groove-sequential.jpg) · [同一小節のメニュー](../../legacy/windows/docs/analysis/original-gui/figures/evt-21-groove-occupied-measure.jpg) | 新規挿入の対象を小節として表示し、4拍目からでも小節頭を選べるようにする。保存後の `cmnd` は3072 ticks・type 1・level 3・range 2・repeat 2を確認する。読込済みの拍途中のCommandは元の時刻を保持し、StyleでFillと通常Patternの切替を回帰確認する |
| 2 | **Lyric（照合済み）**。第2小節第2拍に2件を揃えるとCycle Lyricsが有効、Insertが無効になり、表示とPropertiesが切り替わる。[Cycle Lyrics](../../legacy/windows/docs/analysis/original-gui/figures/evt-40-cycle-lyrics-menu.jpg) · [保存値](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#保存別起動での照合) | 開始3840／3841 ticks、Belongs Toは両方3840、Timingは8／16。日本語を含む2件を入力し、Cycleだけでは文書も履歴も変化しないこと、編集とUndoは選択した1件に作用することを確認する。別起動でUTF-16LEの本文と物理・論理時刻を照合し、Macで採用する通知時刻の規則で検証する |
| 3 | **Marker／Enter Switch Point（照合済み）**。同じGridで上下段から別々に挿入でき、選択でPropertiesのTypeが変わる。Mark RangeのMeasures／Beats／Gridsを開き、Escで閉じた状態が記録されている。[上下段](../../legacy/windows/docs/analysis/original-gui/figures/evt-48-marker-and-switch-point.jpg) · [範囲メニュー](../../legacy/windows/docs/analysis/original-gui/figures/evt-51-marker-range-menu.jpg) | 両段の4224 ticksを `MARK` の `play` と `vals` で確認する。範囲メニューの取消しと、採用した範囲操作の確定・Undoを試す。別起動でTypeと時刻を復元し、Transitionで送り元のMarkerと送り先のEnterを別々に検証する。原版で未観測の範囲確定規則はIとして記録する |
| 4 | **Mute／Remap（照合済み）**。PChannel 2の全体Mute、拍の切替、Clearと、PChannel 3から6へのRemap。別起動で一覧の表示位置2〜5と `X`／`6` が戻る。[Remap後](../../legacy/windows/docs/analysis/original-gui/figures/evt-63-remap-applied.jpg) · [PChannel追加の取消し](../../legacy/windows/docs/analysis/original-gui/figures/evt-70-pchannel-17-cancel.jpg) | `mute` の消音区間3840〜4608／5376〜6144 ticksとRemapの開始3840 ticksを照合する。PChannel 17追加を取り消して `mutu` の0〜15を保持し、折りたたみ・再展開と別起動で表示位置を検査する。対応済みの下位Remapと消音はPCM・MIDIで回帰確認する。原版で確認できた上位Remapは編集・保存まで。Macで元の経路を使う現行挙動を比較記録に残す。[原版の保存値](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#保存別起動での照合) · [Macの経路処理](../../modules/music/src/channel.cpp) |

同じReleaseで保存・別起動し、4行の表示、選択を切り替えた浮動Properties、対象外のSegmentと既存トラックの保存値を確認する。画面は原版の4トラック追加後・編集後・別起動の状態に対応付ける。[追加直後](../../legacy/windows/docs/analysis/original-gui/figures/evt-12-four-tracks.jpg) · [別起動のProperties](../../legacy/windows/docs/analysis/original-gui/figures/evt-78-reopened-switch-point-properties.jpg)

Help（D）の3トラックも確認する。ParameterはStage→Object→Parameterの候補切替、Cancel、曲線の描画と編集、保存・別起動・WAVをVelocity Toolで照合済み。Segment TriggerではSegment／Motifの切替、トリガーだけのBoundary上書き、予約時刻と参照先文書の保持を照合済み。Script Trackでは `<None>` からScriptとRoutineを選び、表示名・2つの時刻・Timingを別起動の実行ログとWAVまで照合済み。未対応の効果・対象は候補表示と既存データの保持を確認する。[Parameter Controlの検証](../development/reconstruction-gui-parameter-2026-11-12.md) · [Segment TriggerとScript Trackの検証](../development/reconstruction-gui-timed-events-2026-11-12.md) · [3トラックのHelp図と条件](../../legacy/windows/docs/analysis/original-gui/seg-14-control-triggers-script.md)

### GUI-06Cと06Dの受入手順

ContainerとToolGraphは新規作成一覧の原版撮影（O）と、同梱Helpのレイアウト・操作（D）を基準にする。Script DesignerとMessage WindowもHelpを使い、Help Viewerの開閉は過去の原版操作（O）に照合する。すでに実装した参照解決、Velocity Tool、限定Script実行を使って、同じ小さなProjectを段階的に組み立てる。[新規作成一覧の原版撮影](../../legacy/windows/docs/analysis/original-gui/figures/harm-63-new-chordmap-selected.jpg) · [ContainerとToolGraphのMac実装](../development/reconstruction-r6-container-toolgraph-2026-11-11.md) · [ScriptのMac実装](../development/reconstruction-r6-script-2026-11-11.md)

| 順 | 操作 | Releaseで揃える結果 |
| --- | --- | --- |
| **1 Container（照合済み）** | 空のContainerのTreeに `Embed Runtime`／`Reference Runtime` を表示する。`Add/Remove Files` は利用可能な文書と2つの格納先を並べ、2本のSegmentを振り分ける。Reset／Cancel／確定、同一項目の重複、`Locate in Tree`、Script Contentの識別名変更を試す。 | 選択・復帰先と保存の対象を照合する。設計時リンクと実行用の埋め込み・参照はHelpと保存値に基づいて意味を確認し、すでに実データを埋め込んだMac文書も開いて再保存する。実行用書き出しとCache設定は、実データに作用する範囲と試験結果を記録する。欠落参照は名前と元データを保持し、同じ参照を再解決して試聴する。[UI11と3一覧のHelp図](../../legacy/windows/docs/analysis/original-gui/ui-11-container.md#addremove-files-と参照の-properties) |
| **2 ToolGraph（照合済み）** | 独立文書とSegment／AudioPathの子から開く。左のPChannel Group、中央のTool列、右のTool Paletteを使い、組込みToolを追加し、セルの割当と列の順序を変える。 | 2つのPChannelで片側だけに作用させ、Toolの順序・ゲイン・Parameter Controlの対象を変えて発音を照合する。保存・別起動後も同じ割当と順序で演奏できる。未登録クラスを含む合成Graphは識別子、データ、列位置を保持し、実行対象の状態を表示する。Helpの例示Paletteと現在利用できるToolの出典を記録する。[UI12と割当のHelp図](../../legacy/windows/docs/analysis/original-gui/ui-12-toolgraph-designer.md#3つのペインと割り当て) |
| **3 Script DesignerとMessage Window（照合済み）** | 左にSource、右上にRoutinesとRefresh、右下にVariablesのName／ValueとReinitializeを置く。ルーチンをダブルクリック、右クリックの `Call Routine(s)`、ルーチン一覧にフォーカスがあるときのCtrl+Rから呼び出し、複数選択時は一覧順に実行する。変数のValueをクリックまたはCtrl+Eで編集し、Reinitialize前後の状態と次の呼出しを確認する。Script／InfoのPropertiesで名前・言語・ロード時設定を確認する。 | 同じ2つのaliasで正常なRefreshと発音を確認する。構文エラーで古いルーチンが実行できなくなり、修正後のRefreshで復帰する。`Add-Ins > Message Window` に手動実行とScript TrackのTrace、構文エラー、欠落aliasの行番号を表示する。窓を閉じて開き直し、元の選択と結果を確認する。Designerを閉じた状態でもScript Trackのメッセージを追えることを確認する。Sourceを保存し、別起動で同じルーチンを呼ぶ。現在の限定実行範囲と、原版の再初期化・エラー表示をどこまで再現したかを記録する。[UI10のHelp図と操作](../../legacy/windows/docs/analysis/original-gui/ui-10-script-designer.md) · [Macの検証](../development/reconstruction-gui-script-designer-2026-11-12.md) |
| **4 Help（照合済み）** | `Help > Contents` で独立窓を開く。左の目次、右の本文とリンクから、Segment、Container、ToolGraph、Script、FileOutputのMac版の手順へたどれるようにする。原版の初期画面を基に、履歴のない状態と、ページ移動後の戻る／進むを確認する。 | 編集中の文書を開いたままHelpを開閉し、Project、選択、編集位置、未保存の入力を維持して操作を再開できる。原版で開閉を確認した範囲と、検索・F1等の追加候補を区別して記録する。[UI14の原版撮影と追試範囲](../../legacy/windows/docs/analysis/original-gui/ui-14-help.md#開く閉じる操作) · [Macの検証](../development/reconstruction-gui-help-2026-11-12.md) |

### S5とS6を同じProjectで通す

Script Designerまで照合したProjectに、GUI-06Bで扱ったAudioPathのSendと2つのFileOutputを組み込んだ。S5の通常操作、保存・別起動と2本のWAVを照合した。S6では参照欠落、取消し、保存失敗からの再試行を確認し、復旧後のPCMをS5と照合した。外部参照と埋め込みのSegmentには発音区間を識別できる素材を使った。[S5の検証](../development/reconstruction-gui-s5-2026-11-12.md) · [S6の検証](../development/reconstruction-gui-s6-2026-11-12.md)既存の個別試験を参照し、機能を組み合わせたときの選択・参照・出力の変化を確認する。[ToolGraphの検証](../development/reconstruction-gui-toolgraph-2026-11-12.md#保存値と演奏) · [Buffer別収録の検証](../development/reconstruction-gui-file-output-2026-11-12.md#releaseでの照合)

| 順 | 操作と確認 |
| --- | --- |
| **1 S5の通常操作（照合済み）** | TreeとContainerから2つのaliasをたどり、Script DesignerからPrimaryとSecondaryを開始する。Script Trackから時刻付きのTraceを出し、Message Windowの順序とLyricの通知時刻を照合する。PChannelを限定したToolとAudioPathのSendを通し、対象と対象外の音を区別できるようにする。[Containerの参照資料](../../legacy/windows/docs/analysis/original-gui/ui-11-container.md) · [ToolGraphの参照資料](../../legacy/windows/docs/analysis/original-gui/ui-12-toolgraph-designer.md) |
| **2 S5の別起動と収録（照合済み）** | Projectを保存し、別プロセスで開き直して同じ操作を再演する。再読込したalias・Tool列と割当・Send先を確認し、2つの連番WAVを同じ収録から生成する。各WAVの長さ、演奏開始を基準にした発音フレーム、左右の信号、停止後の無音または残響を入力と照合する。画面の通知、Core Audio callback、WAV、音響録音・聴取は各々の確認結果を残す。[FileOutputのHelp図と条件](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export.md#wavemidi-export-toolbar) |
| **3 S6の失敗と保全（照合済み）** | S5の保存結果を作業コピーにし、外部参照の欠落、対応外Tool、実行できないルーチンを個別に発生させる。欠落の名前と実行エラーの行を表示し、失敗後も独立したルーチンを実行できることを確認する。誤った参照への変更と出力先の上書きを取り消し、保存値と既存出力のハッシュを確認する。未知Toolの識別子と生データを無変更保存で検査する。[未登録Toolの参照資料](../../legacy/windows/docs/analysis/original-gui/ui-12-toolgraph-designer.md) · [Scriptの診断の参照資料](../../legacy/windows/docs/analysis/original-gui/ui-10-script-designer.md#script-properties-とメッセージ) |
| **4 S6の復旧（照合済み）** | 参照を戻し、Sourceを修正してRefresh、保存・別起動する。修正対象のRIFF差分と元入力の保全を確認する。修正後にS5と同じ参照・通知・発音を確認し、復旧を妨げる残差を該当工程へ戻す。 |

補助アプリに対応する試聴経路はR7で照合済み。StylePlayerは生成・進捗・Motif試聴を確認した。FarmGameは資料（D）を基に、合成ProjectのScriptとTransportで背景の切替、Birdの重ね再生、一括停止を確認した。[StylePlayer](../development/reconstruction-r7-s4-2026-11-12.md) · [Farmの試聴経路](../development/reconstruction-r7-farm-2026-11-12.md)。[補助アプリのリソースと追試範囲](../../legacy/windows/docs/analysis/original-gui/ui-14-companion-apps.md)

## 進捗

GUI-04CではSynth Statusの停止後のピークとReset、Output StatusのPChannel別の消音と改名をReleaseで照合した。メトロノームとMIDI/Performance Optionsは6/8のクリックと録音開始、機器・AudioPath・発音上限の取消しと別起動を確認した。Secondaryは準備時間とBookmarkを別起動で復元し、再演奏と欠落時の再選択を照合した。Controlling Segmentと3種のCut Offはテンポ・保持音・個別停止・別起動を照合した。DLS Conditionsは試聴先別のRegion・PCM、未知条件の保持、取消しと別起動をReleaseで照合した。[DLS Conditionsの検証](../development/reconstruction-gui-dls-conditions-2026-11-12.md) · [Controlling SegmentとCut Offの検証](../development/reconstruction-gui-manual-control-2026-11-12.md) · [Bookmarksと準備時間の検証](../development/reconstruction-gui-bookmarks-2026-11-12.md) · [Synth Statusの検証](../development/reconstruction-gui-synth-status-2026-11-12.md) · [Output Statusの検証](../development/reconstruction-gui-output-status-2026-11-12.md) · [Transport Optionsの検証](../development/reconstruction-gui-transport-options-2026-11-12.md) · [補助表示の受入](#補助表示と試聴設定の受入)

GUI-06DのScript DesignerとMessage WindowをReleaseで照合した。Source修正、手動実行とTrackの行番号、Designerを閉じた再演奏、別起動での外部・埋め込み参照の試聴を確認した。Helpでは目次・本文リンク・閲覧履歴と、未保存のSourceの選択範囲に戻る操作をReleaseで照合した。[Helpの検証](../development/reconstruction-gui-help-2026-11-12.md) · [Script Designerの検証](../development/reconstruction-gui-script-designer-2026-11-12.md)

GUI-06BのAudioPath Designerでは4列とPalette、挿入・ドラッグ・順序、Send先の変更、保存した埋め込み経路とミックスWAVを照合した。[AudioPath Designerの検証](../development/reconstruction-gui-audiopath-designer-2026-11-12.md)

GUI-06AのParameterはStage別のToolとDMOの候補、Cancel、カーブの描画、開始移動と反転、別起動とWAVを照合した。Segment TriggerとScript Trackは参照と取消し、Boundaryの上書き、別起動と発音を同じProjectで照合した。[Parameter Controlの検証](../development/reconstruction-gui-parameter-2026-11-12.md) · [Segment TriggerとScript Trackの検証](../development/reconstruction-gui-timed-events-2026-11-12.md)

GUI-01の空Project、作成直後のSegment、CC切替、2文書・Properties、有限ループと現行の表示切替をReleaseで採取した。原版のケースとMacの差は[Mac Releaseの比較基準](../development/reconstruction-gui-baseline-2026-11-11.md)に記録した。

GUI-02の作成では、20／21小節とClocktime、両ダイアログの取消し、17種の一覧、複数追加のUndo／Redo、Project保存・再読込を確認した。Clocktimeの厳密な再生終端はGUI-04で検査済み。内蔵Pattern Trackと追加後のストリップ開閉は対応する後続工程で扱う。[Segment作成・追加の実装と検証](../development/reconstruction-gui-segment-creation-2026-11-11.md)

GUI-02のView・文書操作では、通常2段・Synth追加3段・利用可能な全6段を撮り、通常表示と全表示を再起動後に復元した。ツリーの論理Segment選択で、編集中の文書と進行中の演奏を保ち、Propertiesと次回Primaryが切り替わることを確認した。子窓の上下・左右・Cascadeを確認済み。未接続の補助ツールバーは対応するGUI-04〜06で扱う。[View・Tree・文書整列の記録](../development/reconstruction-gui-view-2026-11-11.md)

GUI-02の浮動Propertiesを実装し、4タブ、TimeSigの選択とF11のフォーカス、入力と文書履歴をReleaseで確認した。別起動で前回のProject、Properties位置、文書を開いたときのTimeline表示を復元し、無編集再保存をSHA-256で照合した。[浮動PropertiesとProject再起動の記録](../development/reconstruction-gui-properties-reopen-2026-11-11.md)

GUI-02の子窓を最小化・復元し、位置・寸法・Part・横位置・選択と演奏の継続をReleaseで確認した。子の最大化中はツリーを表示し、メニュー行の子窓操作と文書切替、通常枠の復元を照合した。複数の最小化枠と閉じる操作を確認し、入力3ファイルのSHA-256が一致した。[子窓の最小化・復元の記録](../development/reconstruction-gui-mdi-2026-11-11.md)

GUI-02のInfoではVersionの4欄と複数行Information、GUIDの生成・取消し・Undo／Redoを確認した。Project、SegmentRef、Containerのリンク更新を保存ファイルから照合し、別プロセスのCore Audio callbackとContainerの試聴を確認した。GUID変更を含む保存が途中で失敗した場合の復旧も検証した。[VersionとGUIDの記録](../development/reconstruction-gui-info-2026-11-11.md)

GUI-02のSegmentタブでBar・Beat・Grid・TickのStartを編集し、Length取消し後のStart保持を確認した。可変テンポの21小節と6/8のClocktimeを保存・別プロセスで復元し、Play From StartをCore Audio callbackで照合した。グループ切替等の残る画面差は実装記録に示す。[StartとLengthの記録](../development/reconstruction-gui-start-length-2026-11-11.md)

GUI-03のTimelineでTimeSigヘッダー、空セルとルーラー範囲の選択表示を分け、Sequence Partを独立して開閉した。PChannel 2／10の追加・音符入力、混在トラックでのPChannel別選択、第11小節・開閉・鍵盤位置の別起動復元を確認した。[ヘッダーとSequence Partの記録](../development/reconstruction-gui-sequence-parts-2026-11-11.md)

GUI-03でPart内にPBend／Expressionを積み重ね、CC要約、曲線の描画と終点操作、F11のReset、Undo後のバイト一致をReleaseで照合した。別起動でPartごとの開閉と値を復元し、Core Audio callbackとWAVを確認した。[CCレーンと曲線の記録](../development/reconstruction-gui-cc-2026-11-11.md)

GUI-03でPart別の1半音スクロールと縦ズーム、右下の横ズーム、右端を保つ縮小、スクロール後のTimeSigをReleaseで照合した。別起動で表示を復元し、停止中とPrimary演奏中にPartのDLS鍵盤を試聴した。[鍵盤試聴と縦横ズームの記録](../development/reconstruction-gui-keyboard-2026-11-11.md)

GUI-03でノート左右端・中央の操作、矩形選択、Grid／Noneの論理時刻とoffset、Merge／Overwrite、文書をまたぐ貼り付けとUndoをReleaseで照合した。[ノート操作と貼り付けの記録](../development/reconstruction-gui-note-editing-2026-11-11.md)

GUI-03でTempoのCycleとルーラー時点のBPM、6/8・3分割と5分割のSnap、TimeSigのCancelを確認した。SGPの保存値、別プロセスでのCore Audio callback、WAVの発音位置を照合した。手動スクロール時に補う薄いラベルはMac側で先行する最新値を採用した。Insertキーの入力と音響録音・聴取は未検証。[TempoとTimeSigの記録](../development/reconstruction-gui-tempo-meter-2026-11-11.md)

GUI-04では、先頭／現在位置からの再生、Elapsed／Offset、Play Cursorの横追従と解除、有限ループ、即時／Barline停止をReleaseで照合した。追従のオン・オフでCore Audioの発音フレーム数が一致した。[Transportの位置表示と停止の記録](../development/reconstruction-gui-transport-position-2026-11-12.md)

GUI-04のLoopタブで両方式の端点と無効表示、ResetのUndo、Infiniteの保存・別起動を確認した。Clock Timeの3〜5秒で1回折り返し、計7秒で終了した。Music TimeのInfiniteは保存済みBarlineで停止した。[Music TimeとClock Timeのループの記録](../development/reconstruction-gui-clock-loop-2026-11-12.md)

GUI-04でSecondaryの複数枠、浮動／ドック、枠別の試聴設定、2 Segmentと1 Motifの同時発音、Primaryの拍子による個別停止と一括停止・予約取消しをReleaseで確認した。[Secondaryツールバーの記録](../development/reconstruction-gui-secondary-toolbar-2026-11-12.md)

GUI-04で演奏のWAV収録を実装し、Core Audio出力を含むReleaseで確認した。演奏前後の無音、PrimaryのSequenceとWave、手動Secondary、収録の取消し・確定失敗・再試行を照合した。[演奏WAV収録の記録](../development/reconstruction-gui-wave-capture-2026-11-12.md)

GUI-04の演奏MIDI収録は、待機の取消し、6/8の先頭空小節、Tempo・拍子・CC、Motifの反復、自然終了と即時停止のNote OffをReleaseで確認した。保存失敗後の再試行と、4つのSMFの独立読取も完了した。[演奏MIDI収録の記録](../development/reconstruction-gui-midi-capture-2026-11-12.md)

Style Trackの生成PatternとSegmentRefの内部Secondaryを演奏MIDIへ接続した。Primaryと同じPChannel・音高を使う演奏を別トラックに記録し、ループ・Pattern切替の停止を照合した。Primary自然終了後は残る子の時計で収録し、SMFの終了位置まで確認した。[内部演奏のMIDI収録の記録](../development/reconstruction-gui-nested-midi-2026-11-12.md)

手動Primary Queueでは、有限ループ→First→Bridge→Secondを同じTransportで演奏し、切替のNote OffとNote OnをSMFで照合した。InfiniteではStop at Next Measureで待機予約を取り消した。続いてSegment Triggerの明示／Default Queueを保存し、別起動とWAV・SMFで照合した。[手動Primary Queueの記録](../development/reconstruction-gui-primary-queue-2026-11-12.md) · [文書のPrimary Queueの記録](../development/reconstruction-gui-trigger-queue-2026-11-12.md)

Invalidationの3モードで、保存済みDefault、保持した音符とCC Resetの時刻、打ち切ったSecondaryからの後続発音をReleaseで確認した。手動切替の結果は下記の実装記録で照合する。[Invalidationの記録](../development/reconstruction-gui-invalidation-2026-11-12.md)

SecondaryがControl Secondaryの開始・終了とPrimaryのTempo変更をまたいで追従し、PrimaryのみのStop後に自身のテンポで継続することをReleaseで照合した。WAVとSMFの開始・終了位置、別プロセスの範囲WAV、エンジン試験での変更前に予約したBeat／BarとQueue越しのAlignを確認した。[共有時計の記録](../development/reconstruction-gui-shared-clock-2026-11-12.md)

手動切替でSecondaryとStyleを3モードに沿って保持・打ち切り、別プロセスの仮想Core MIDIでPrimaryのNote Off／CC Resetを確認した。[手動切替の記録](../development/reconstruction-gui-nested-invalidation-2026-11-12.md)

S2の統合Projectで音符・CCの編集と保存、別起動、ループとQueue、変更前に予約したBeat／Barと手動切替を一巡した。PCMとSMF・仮想Core MIDI、範囲書き出しを照合した。[S2の受入記録](../development/reconstruction-gui-s2-2026-11-12.md)

GUI-02AでStandardとTransportをコンパクトにし、子窓最大化・PChannel 10展開で原版とMacの横位置を照合した。Macの2／3／6段で第1〜7小節の開始位置を維持し、900 ptでの行送り、収録取消し、通常表示とPartの別起動復元を確認した。[ツールバーの実装・照合記録](../development/reconstruction-gui-toolbar-density-2026-11-12.md)

GUI-03Aではルーラー・ロール・2つのCCレーンで小節線と拍線を揃え、縮小・横スクロール後に線上のクリックで小節頭を選択した。ノートの中央・左右端とCC端点のプレビュー・Esc・確定を採取し、Undo後と取消し後のSGPを照合した。[Timelineの実装・照合記録](../development/reconstruction-gui-timeline-gestures-2026-11-12.md)

GUI-02Bでは、Alpha再生中にBravoをPropertiesと次回のPrimaryに選んだ。文字欄とTimelineの履歴を照合し、Bravoを別ディレクトリへ保存した。上書き取消し、編集窓とProject／アプリの閉じる操作、元のファイルのハッシュ、外部参照の再演奏と96,000 framesのWAV一致を確認した。[2文書・保存・参照の検証](../development/reconstruction-gui-document-close-2026-11-12.md)

GUI-05AではPartとBands行から同じ子窓を開き、復帰先、PChannelの追加と取消し、格子・Properties、Organ 1・Room、空のDLS選択の取消しをReleaseで照合した。[Band子窓と保存の検証](../development/reconstruction-gui-band-editor-2026-11-12.md)

GUI-05BではRoomの打楽器鍵盤、実時刻2303での発音切替、左右のWAV、外部DLS参照とStyle所有を照合した。[Band演奏と所有の検証](../development/reconstruction-gui-band-playback-2026-11-12.md)

GUI-05Cでは空のDLS CollectionからToneを取り込み、Regionの編集・試聴、Band割当、独立WaveのPCM編集・配置を同じProjectで行った。別起動後のDLSとWaveの発音を区別し、範囲WAVの全サンプルを独立計算と照合した。[S3の制作と再演奏](../development/reconstruction-gui-dls-wave-s3-2026-11-12.md)

Wave Trackでは2段のVariation、空行への配置と取消し、Layerの挿入・縦移動、Part追加、別起動時の表示を照合した。Layer移動の前後でVariation 1のWAVが全バイト一致し、Variation 2も元PCMと照合した。[Wave TrackのLayerとVariation](../development/reconstruction-gui-wave-layers-2026-11-12.md)

GUI-05Cの項目PropertiesではEnd固定・Length固定とループ長、音量・音程・Offset・VariationをReleaseで編集・保存した。別起動の演奏と、5本のWAVのWave区間を独立照合した。Music Timeの保存tickと、欠落配置のOpen Waveも確認した。[Wave項目Propertiesの検証](../development/reconstruction-gui-wave-properties-2026-11-12.md)

GUI-05CのTree配置はファイル行と子ノード、Layerの無名行、別PChannelを確認した。Wave参照の変更は元の配置値を保ち、別起動後に新しいWaveを開いて再演奏した。[TreeからのWave配置と参照先の変更](../development/reconstruction-gui-wave-tree-2026-11-12.md)

Wave時刻欄を追加したS3では、DLSの制作からClock Time／Music TimeのWave配置・編集・再保存・別起動まで通した。Music Timeは6/8・5グリッドと負のTick、Clock Timeは100 ns精度を確認した。範囲WAVの96,000 framesを独立計算と照合し、左右のint16誤差は0だった。[Wave時刻欄とS3の統合照合](../development/reconstruction-gui-wave-time-s3-2026-11-12.md)

GUI-05DのStyle Designerでは、4/4・120 BPMの新規Style、上段のPattern表と下段のMotif一覧、Treeとの双方向選択を確認した。合成のHeartland相当とBandなしの旧ヘッダーを使い、Default Bandの変更、保存と別起動、無変更のSTPのバイト一致を照合した。単独MotifはCore Audio callbackで確認済み。[Style Designerの検証記録](../development/reconstruction-gui-style-designer-2026-11-12.md)

GUI-05DのMotifは、Treeから開く3タブ、選択の追従、Start／Loopの有効条件、変更と取消し、Undo／Redo、別起動を照合した。Motif所有BandとStyle Bandの単独試聴、保存したBeat境界での重ね再生、個別停止後のPrimaryの継続をWAVで確認した。[Motifの検証記録](../development/reconstruction-gui-motif-properties-2026-11-12.md)

GUI-05Eの内蔵Patternでは、Add New TracksとTimeline・Treeの入口、ピアノロール、Track Groups、Enable PlayをReleaseで確認した。親SegmentのDMPTに保存し、別起動で音符を復元して、Bandが異なる2小節の再演奏とWAVを照合した。[内蔵Patternの検証記録](../development/reconstruction-gui-embedded-pattern-2026-11-12.md)

GUI-05Eの外部Styleでは、Emptyから参照を割り当て、同じ操作で取り込んだ112 BPMとSegment所有のBandを確認した。Styleの音符編集とSegmentのBand編集を保存値で分けて照合し、固定Seedで2 Patternの順序とWAVを別起動で再現した。[外部Styleの検証記録](../development/reconstruction-gui-style-track-2026-11-12.md)

GUI-05Eの和声では、Project2相当のChordmap参照、Group F、Cadence、既存Chordを保存した。前提不足の警告・取消し・履歴を保存値で照合した。内蔵Patternと外部Styleの両経路で、生成したChordを別起動後の相対音符とDLSの発音まで追い、192,000 framesのWAVが全バイト一致した。[ChordmapとCompose Chordsの検証](../development/reconstruction-gui-compose-chords-2026-11-12.md)

GUI-05EのStyle Trackでは、Flagsの無効化、固定Seedでの5回のPattern、後続Bandと保持音をReleaseで照合した。別起動で収録した10秒のPCMと、範囲WAVの対応する96,000 framesがそれぞれ全バイト一致した。[反復と後続Bandの検証](../development/reconstruction-gui-style-repeat-2026-11-12.md)

GUI-06Aでは4トラックを同じSegmentに追加し、Grooveの小節単位の編集とLyricの同拍内Cycleを実装・照合した。RIFF、別起動のProperties、Core Audio通知、StyleのFillを含むWAVを確認した。同じProjectでMarkerの上下段と範囲、Muteの一覧・行操作とRemapを続け、4行の別起動、送出しMarkerと受入れEnter、消音区間と保存値を照合した。[GrooveとLyricの検証](../development/reconstruction-gui-groove-lyric-2026-11-12.md) · [Marker・Muteと4トラックの検証](../development/reconstruction-gui-marker-mute-2026-11-12.md)

GUI-06BのFileOutputは別起動したProjectの2バッファを同時に収録し、自然終了を挟んだ2回の再生、連番、分離と無音区間を照合した。ミックス収録に切り替えた場合も範囲WAVと一致した。[FileOutputの実測](../development/reconstruction-gui-file-output-2026-11-12.md)

GUI-06CのContainerでは、3一覧とTreeのドロップ、参照Properties、Script Contentの識別名変更を照合した。設計用の3リンクを別起動で復元し、実行用ファイルに埋め込んだSegmentとDLSの試聴、外部参照欠落後の復旧を確認した。[Containerの検証](../development/reconstruction-gui-container-2026-11-12.md)

GUI-06CのToolGraphでは3ペイン、グループと割当セル、Paletteのドラッグ、Tool列の順序とPropertiesを照合した。SegmentとAudioPathで保存・別起動し、Parameter Controlの対象の維持、未知Toolの保持、2つのPChannelの発音をWAVで検証した。次は同じProjectでScript DesignerとMessage Windowを扱う。[ToolGraphの検証](../development/reconstruction-gui-toolgraph-2026-11-12.md)

## 比較の記録と完了条件

### Releaseで最初に揃える比較ケース

原版の通常／全表示は子窓を最大化し、PChannel 10を展開した状態。GUI-02AではMacも子窓の最大化、Part、左端と小節幅を揃え、通常／Synth追加／利用可能な全段を撮影した。合成入力は原版の記録にある4音の保存値を参照した。次の比較でも、原版の入力を取得できないケースは合成入力の条件を記録する。[原版の通常表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-19-compact-segment.jpg) · [原版の全表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) · [Macの採取条件と結果](../development/reconstruction-gui-toolbar-density-2026-11-12.md)

| ケース | 基準にする原版の画像・状態 | Macで保存する結果 |
| --- | --- | --- |
| **S2／GUI-04B 境界再生** | 有限ループの折り返しとBarline停止。予約や共有時計の細部は形式・Helpを補う。[折り返し後](../../legacy/windows/docs/analysis/original-gui/figures/loop-repeat-one-08.jpg) · [停止直後](../../legacy/windows/docs/analysis/original-gui/figures/loop-stop-barline-07.jpg) | 予約直後、境界の前後、停止後のTransportとTimeline。PCMの発音／終了フレームとMIDIイベントを並べ、原版画像から確認できる停止位置と、Macで決めた共有時計の規則を記す |
| **S2／GUI-04C・D 演奏設定と試聴の復元** | Oの全表示で空の4枠とBookmarkの入口を確認する。メトロノームの設定とSecondaryの右クリックはDの図を使う。[全表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) · [TransportとSecondaryのHelp](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export.md#transport-options) | 6/8のカウントとPlay Cursorの開始位置、機器あり／なし、枠別の設定確定／取消し、Bookmarkの別起動と参照欠落を記録する。設定を呼び戻して再演奏し、2枠の開始・停止と元文書の境界を照合する |
| **S1／GUI-02A 通常と全表示** | Viewのチェック、2／3／9段とTimeline上端 y=105／135／315。空のSecondaryと出力欄も見える。[通常のチェック](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-20-view-compact.jpg) · [Synth追加](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-21-show-synth.jpg) · [全表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) | Viewのチェックと各段、ツールバー増減による作業領域上端の移動量、Treeの幅・見える小節数。全表示で各段の入口と無効状態を比較し、通常へ戻したときの選択と位置を記録する |
| **S2／GUI-03A ノートと複数CC** | SequenceのPChannel 1を開き、PBendを選択し、Expressionも展開。ルーラーと各レーンで拍線が揃う。[2つのCCレーン](../../legacy/windows/docs/analysis/original-gui/figures/cc-36-expression-lane.jpg) · [ノート選択](../../legacy/windows/docs/analysis/original-gui/figures/cc-45-note-selection.jpg) · [CC選択](../../legacy/windows/docs/analysis/original-gui/figures/cc-46-curve-selection.jpg) | 同じ状態で選択とドラッグの前後、取消し、スクロール後を撮る。ルーラーと各レーンの同一tickの横位置、変更対象のlogical time／offset、Undo後の保存値を確認する |
| **S1・S6／GUI-02B 文書の対象と復元** | Segment2をツリーで選んだときのPropertiesとTransport、別起動後の第11小節からの表示。[ツリーの対象切替](../../legacy/windows/docs/analysis/original-gui/figures/props-23-tree-target-segment2.jpg) · [再起動後のSegment](../../legacy/windows/docs/analysis/original-gui/figures/reopen-04-segment-opened.jpg) | 操作ごとの文書ID、フォーカス、Undoの対象、別名保存の参照解決、別起動での表示と再演奏。Closeを取り消した場合は元の画面へ戻った状態を記録する |
| **S3／GUI-05A・B Band0** | PChannel 1・2・10の一覧と格子、閉じた後の親画面、別起動後のRoomと打楽器鍵盤。[復元した子窓](../../legacy/windows/docs/analysis/original-gui/figures/timed-94-restored-band.jpg) · [親のSequence](../../legacy/windows/docs/analysis/original-gui/figures/timed-98-room-in-parent.jpg) | 2つの入口と復帰先、列・マーカー・有効状態、Pan R29／Vol 92と保存PChannel、別起動後の音色・左右レベル。元のGM音色との比較は音源の来歴が揃う場合に行う |
| **S3／GUI-05C DLS試聴条件** | Oで確認したDLS Conditionsの段と空CollectionからInstrumentを作る入口。条件式は利用可能な形式資料を使う。[全表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) · [DLSの観測](../../legacy/windows/docs/analysis/original-gui/ui-07-dls-wave-instrument.md) | 条件が真／偽の場合のRegionとPCM、未知条件の表示、条件・PCMの保存値を記録する。DLSとWaveの制作・配置を行い、別起動で参照と試聴を確認する |
| **S4／GUI-05D・E Motifと和声** | Styleの上下2一覧、accordionの3タブ、Style TrackのSeed Variations、ChordMapのみのCompose Chords警告。[Styleの原版画面](../../legacy/windows/docs/analysis/original-gui/figures/style-archive-03-heartland.jpg) · [Compose Chords警告](../../legacy/windows/docs/analysis/original-gui/figures/harm-77-compose-map-only.jpg) | [同じProjectでの操作](#s4を同じprojectで通す)で、共有Partと編集先、和声生成、Motifの重ね再生・個別停止、別起動を照合する。警告と個別設定は確認済みの結果を参照する |
| **S5／GUI-06A 時刻付きトラック** | 第2小節のFill、同一拍のLyric、上下段のMarker、MuteとRemapを含む別起動画面。[別起動の原版画面](../../legacy/windows/docs/analysis/original-gui/figures/evt-75-four-tracks-reopened.jpg) | [4トラックの操作](#gui-06aの受入手順)で、表示単位、選択とメニュー、保存値、通知・演奏を照合する。原版の証拠がある表示・保存と、Macで測った演奏を個別に記録する |
| **S5・S6／GUI-06B〜D 拡張エディター** | FileOutputの連番とBuffer、Containerの2つのRuntimeフォルダー、ToolGraphの割当セル、Script DesignerとMessage WindowはDの図。Helpを閉じて戻った状態はOの撮影。[FileOutputのHelp図](../../legacy/windows/docs/analysis/original-gui/figures/ui13-export-help-file-output.gif) · [Helpを閉じた原版の画面](../../legacy/windows/docs/analysis/original-gui/figures/help-archive-04-after-close.jpg) | 参照と埋め込みの保存差、Tool割当とルーチンの発音、別起動のBuffer別PCM、欠落と復旧を1つのProjectに結ぶ。現在のReleaseで確認済みの操作と、原版側で追試が必要な操作を出典付きで示す |

### GUI-07で引き継ぐ差分

S1〜S6の照合では、同じReleaseで再現した結果を次の単位で記録する。画面と操作には選択状態を、保存には文書とRIFFフィールドを、演奏には測った時刻と出力経路を添える。

| 代表例 | 根拠と完了時に残す内容 |
| --- | --- |
| **DLS Conditions** | Oは全表示の試聴先とボタンの位置。Iで決めた設定の追加・編集、条件が偽または解決不能のRegion、Core Audioの出力レートと試聴先の指定値を照合した。更新候補で通常のTransportと書き出しにも条件評価を接続し、出力レート別のPCMと試聴プロファイルの効果を照合した。[原版の全表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) · [Macの試聴と保存の検証](../development/reconstruction-gui-dls-conditions-2026-11-12.md) · [TransportとWAVの再試験](../development/reconstruction-r7-dls-transport-2026-11-12.md) |
| **Style／Compose Chords** | OはChordMapだけでの警告。成功時の生成と再現性はD／Iに基づくMacの結果。固定Seedのループと別起動での一致、およびSeed無効時の規則を記録する。StylePlayerは最小サイズでSeed欄・確定・取消しと、別起動後の再生成を照合した。[R7のS4](../development/reconstruction-r7-s4-2026-11-12.md)。[原版の警告と再開手順](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-style.md) · [Macの反復とSeed](../development/reconstruction-gui-style-repeat-2026-11-12.md) |
| **Marker／Mute** | 原版の第2拍→第4拍のドラッグを修正候補で照合し、両端の`X`、取消し、1回のUndo／Redo、別起動の保存値と発音を確認した。PChannel 3→6のRemapは原版の画面と保存値に沿って設定し、更新候補で宛先のDLSとNote OffをWAV／SMFで照合した。`mutu`のバイト配置とRemapの原版の発音は、資料を入手できたときに再照合する。[原版のドラッグ結果](../../legacy/windows/docs/analysis/original-gui/figures/evt-59-mute-drag-result.jpg) · [原版の操作と保存値](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md) · [R7のドラッグ検証](../development/reconstruction-r7-gui-2026-11-12.md) · [MacのRemap演奏](../development/reconstruction-r7-mute-remap-2026-11-12.md) |
| **拡張エディター** | AudioPath、Script、Container、ToolGraphはDの図と保存資料を使う。S5の通常操作とS6の参照欠落・対応外データの回復を結び、対応するDSP・ツール・ルーチンと保存される元データを記録する。[専用エディターの比較順](#専用エディターと統合の比較順) |
| **補助アプリ** | Farm DemoとStylePlayerはダイアログリソース・同梱説明書（D）が根拠。S4でStylePlayerの選択、Re-Compose相当とMotifの開始・停止を照合し、S5では合成素材でFarmのルーチン呼出しとStopを照合した。[配布候補のWAVと操作](../development/reconstruction-r7-farm-2026-11-12.md)。専用画面や素材に依存する残差と、見直せる条件を記録する。[補助アプリの資料](../../legacy/windows/docs/analysis/original-gui/ui-14-companion-apps.md) |

### 最終Releaseの照合順

S1では1280 ptと900 ptの全表示、新規Project、2文書、ViewとTimelineの復元を確認した。同じ候補でS2の編集・別起動・境界再生とWAV／SMF、S3のBand・DLS試聴・Wave配置・別起動とPCMを照合した。StylePlayerの修正候補でS4の画面、再生成、別起動とMotifの個別停止を確認した。S2〜S4の範囲WAVは修正前と一致した。[R7のS4](../development/reconstruction-r7-s4-2026-11-12.md)。同じ修正候補でS5の参照、別起動、2本のBuffer別WAV、埋め込みBirdの個別停止を照合した。S6では参照欠落・保存失敗と取消し、別起動後の復旧とWAVを照合した。GUI-07Bでは最大化時のツールバー・ロールを詰め、閉鎖後の次回Primaryと設定の別起動を確認した。Timelineの拍線・選択・CC、6/8・3分割とスクロール後の入力、保存とWAV／SMFを照合した。PropertiesとTransportは2文書で入力順・取消し・対象切替・再演奏を照合した。Band子窓では表・格子、狭い表示、保存値とRoomの再演奏を照合した。固定JUCEからクリーンビルドしたZIPを展開し、S1〜S6を再試験した範囲と実機の残作業を対応表に記した。[Band子窓の検証](../development/reconstruction-r7-band-2026-11-12.md) · [配布候補と対応表](../development/reconstruction-r7-distribution-2026-11-12.md)。[Timelineの検証](../development/reconstruction-r7-timeline-2026-11-12.md) · [PropertiesとTransportの検証](../development/reconstruction-r7-properties-2026-11-12.md)。[本体と子窓の検証](../development/reconstruction-r7-frame-2026-11-12.md)。[R7のS5](../development/reconstruction-r7-s5-2026-11-12.md) · [R7のS6](../development/reconstruction-r7-s6-2026-11-12.md)[S1の記録](../development/reconstruction-r7-gui-2026-11-12.md) · [S2の記録](../development/reconstruction-r7-s2-2026-11-12.md) · [S3の記録](../development/reconstruction-r7-s3-2026-11-12.md)

固定JUCEからクリーンビルドした候補のバイナリハッシュを記録し、各シナリオの保存・別起動はその候補と素材の作業コピーで行う。修正後に候補を更新した場合は、影響を受けたシナリオと共通の保存・再演奏を再試験して、新しい候補へ結果を結び付ける。

| 工程 | 実施内容 | 受入条件 |
| --- | --- | --- |
| **GUI-07A 統合候補の区切り**（R7-01） | S4をStylePlayerのSeed欄から再開する。確定ボタンとの重なりを解消し、同じProjectで固定Seedの再生成、Motifの個別停止を確認する。続けてS5の通常操作とS6の欠落・取消し・復旧を通す | 狭い作業領域でSeedの入力・確定・取消しができる。S4で再生成した文書と演奏、S5のBuffer別WAV、S6で保持したRIFF・参照と復旧後の演奏が照合できる。候補と素材のSHA-256を記録する。[S4](#s4を同じprojectで通す) · [S5・S6](#s5とs6を同じprojectで通す) |
| **GUI-07B 画面と操作を原版に寄せる**（R7-02） | 下表の原版画像と同じ状態をMacで開き、作業に影響する差から直す。S1の本体、S2のTimelineとTransport、S3のBand子窓の順で進める。StylePlayerの修正結果も下表に結ぶ | 変更した箇所について原版画像・Macの修正前後・操作列が揃う。選択、時刻、保存値、再演奏への影響を該当するシナリオで確認する。近似を採用した箇所は利用時の違いと再確認条件を記す。[優先して詰める差](#優先して詰める差) |
| **GUI-07C 配布候補の確認**（R7-03・照合済み） | 固定submoduleからクリーンビルドし、配布する `.app` で起動、新規・読込、保存、別起動、再演奏を通す。差の修正が触れた経路は同じ入力で再試験する | S1〜S6の対応表から原版ケース、候補の画面、保存と演奏の結果にたどれる。ビルド手順、対象Mac、配布物、制限、音響・機器試験の実施範囲が分かる |

### 優先して詰める差

原版の操作撮影（O）は観測した状態の再現に使う。同梱Helpとリソース（D）は操作の配置と用語を決める手掛かりにする。原版側の試料を使えないケースは、同じPart・拍子・選択・時刻を作る合成入力で比較する。

| 対象と原版の根拠 | Macで行う作業 | 受入条件 |
| --- | --- | --- |
| **本体の密度と子窓（S1、O）**。通常2段、Synth追加で3段、全表示9段。通常から全表示へ切り替えたときのTimeline上端の差は210 px。原版画像は親子とも最大化されている。[通常表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-19-compact-segment.jpg) · [全表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) · [子窓操作](../../legacy/windows/docs/analysis/original-gui/seg-02-mdi.md) | Macも子窓を最大化して撮り直す。メニュー下端を基準に各段の高さ、Treeとstripの境界、第1小節の始点、画面に見える小節と鍵盤行を測る。ツールバーの余白、ラベルの幅、最大化した子窓の操作位置の差から、Timelineの表示面積を削る箇所を詰める | 1280 ptの通常・Synth追加・全表示を撮り、原版に近づいた配置と表示面積を修正前後の寸法で示す。切り替えても第1小節の横位置、左端tick、PChannel 10の展開を保つ。900 ptで第4 Secondary枠と各段の操作に届く。別起動でViewを復元する |
| **Timelineの読み分けと入力（S2、O・照合済み）**。小節・拍・グリッドの線の強弱、空セルとルーラー範囲の選択表示、選択したPBendの赤い曲線とExpressionの独立レーン。[PBendとExpression](../../legacy/windows/docs/analysis/original-gui/figures/cc-36-expression-lane.jpg) · [選択](../../legacy/windows/docs/analysis/original-gui/seg-05-selection.md) · [ノート端とSnap](../../legacy/windows/docs/analysis/original-gui/seg-07-note-gestures.md) | 同じ小節幅・スクロール・選択に揃え、ルーラー、TimeSig、ロール、CCで線の強弱、行間、選択とハンドルの見え方を詰める。ノートの中央と両端、PBend端点、空セルとルーラーの操作を変更後の描画で確認する | 同一tickの線とヒット位置が揃い、対象と操作方向を判別できる。6/8・3分割と横スクロール後も確認する。確定、Esc、Undo／Redoでlogical time・offsetと選択対象を照合し、保存後のWAV／SMFで演奏が変わる範囲を確認する。[Macの照合結果と近似](../development/reconstruction-r7-timeline-2026-11-12.md) |
| **Propertiesの入力順とTransport位置（S1・S2、O・照合済み）**。Start atはBar→Beat→Grid→Tick。Lengthの取消しでStart atを保持する。LoopはRepeatと時間方式で入力可否が変わる。[Start atのTab移動](../../legacy/windows/docs/analysis/original-gui/figures/props-04-start-tab.jpg) · [Propertiesの4ページ](../../legacy/windows/docs/analysis/original-gui/seg-10-properties.md) · [Elapsed／Offset](../../legacy/windows/docs/analysis/original-gui/seg-11-transport-position.md) | 時刻欄の並び、無効表示、Tabと確定時のフォーカスを原版の手順に揃える。ツリーで別文書を選んだ場合は、見えている編集窓、Properties、再生中の文書と次のPrimaryを画面から追えるか確認する | Start atの編集後にLengthだけを取り消すと先の編集が残る。Loopの方式を戻すと元の値が出る。2文書でF11、文字入力、Playを試し、保存先と演奏対象が表示に一致する。停止・折返しのElapsed／OffsetをS2のWAV／SMFと照合する。[Macの操作と演奏収録](../development/reconstruction-r7-properties-2026-11-12.md) |
| **Band子窓と補助画面（S3・S4、O／D・照合済み）**。BandのPChannel表・Pan／Volume・親Sequenceの打楽器鍵盤は原版撮影。StylePlayerのCreate SegmentとPlay Segment & Style Motifsはリソース。[Bandの復元](../../legacy/windows/docs/analysis/original-gui/figures/timed-94-restored-band.jpg) · [親Sequenceの復元](../../legacy/windows/docs/analysis/original-gui/figures/timed-98-room-in-parent.jpg) · [StylePlayerの資料](../../legacy/windows/docs/analysis/original-gui/ui-14-companion-apps.md#styleplayer) | Bandの表・格子・選択と親へ戻る操作を揃える。StylePlayerは選曲と生成の入力をまとめ、Seed、Recompose、Cancelが狭い画面でも重ならないようにする。生成後のMotif試聴と個別停止の入口を確認する | Bandで同じPChannelのPan／VolumeとDrum Kitを別起動後に確認し、親の鍵盤とWAVへ反映される。StylePlayerではSeed 321で設定を保存し、別起動後の再生成結果と重ね再生をS4の基準と照合する。[Bandの保存・再演奏](../development/reconstruction-r7-band-2026-11-12.md) · [StylePlayerの保存・再演奏](../development/reconstruction-r7-s4-2026-11-12.md) |

### 記録方法

- **画面**。主要な新規撮影の基準はWindows 11の1280×800・96 DPI。画像寸法はケースごとに記録し、Mac側は論理寸法とRetina倍率を添える。比較前に表示中のツールバー、最大化の有無、選択、ズーム、スクロールを揃える。内容領域内でペインと行の相対位置、ラベル・開閉、選択色、操作の有効状態を比較し、狭いMacウィンドウでも操作が欠けないことを確かめる。
- **操作と保存**。通常／選択／無効／取消し／Undo／別起動のうち該当状態を再現する。既知フィールドの編集差分、未知RIFFデータと参照の保持を確認する。原版の保存入力が手元にない場合は、観測値を再現した合成fixtureに由来を記す。
- **演奏**。表示上の時刻と独立したPCM／MIDI計測を行う。Clock Timeループは100 nsの端点、混在時の折り返しと終了、Music Timeへ戻した後の値を検査する。Core Audio callback、WAV、仮想／物理MIDI、音響録音・聴取はそれぞれ証拠を記録する。原版撮影の時刻は画面表示の比較に使う。
- **進捗と完了**。ケースごとに、原版ケースID・画像と状態、根拠区分、Macの入力と操作、画面・保存・演奏の結果、残差を記録する。採取したMacのビルド、入力のハッシュ、表示条件も添える。R7では、同じ条件を満たす既存のMac実装記録を引用し、条件の差が結果に影響する箇所は再撮影・再試験してS1〜S6へ結ぶ。主要操作が隠れる、操作が別文書へ作用する、保存で参照が壊れる、予約境界や停止の結果が変わる差は該当工程へ戻して直す。OSのウィンドウ枠やフォント、Help由来の近似、追加観測が必要な細部は対応範囲と再確認条件を記録する。新しい原版操作やWindows側の調査完了を待たず進める。

基準採取・試験結果は `docs/development/` に記録し、Macの撮影やログは `local/evidence/`、正式fixtureは出自・生成条件とともに `tests/fixtures/` で管理する。先行版の受入が済んだ後、現行基盤を[近代化計画](macos-development-plan.md)へ引き継ぐ。
