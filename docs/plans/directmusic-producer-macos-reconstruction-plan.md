# DirectMusic Producerに近いmacOS版を先行再構築する計画

作成：2026-11-10／更新：2026-11-12（日本時間）／原版GUIの調査結果を反映

**実施を一時中断中。** 現在のGUI照合は[実施計画の索引](README.md)を参照する。以下の実績・未検証項目と受入条件は再開時に引き継ぐ。

状態はR7の配布候補まで照合済み。同じRelease候補で、S1の9段表示・新規Project・文書復元、S2の音符・CC編集と境界再生・WAV／SMF、S3のBand・DLS試聴・Wave配置と別起動を照合した。StylePlayerの狭い画面を修正し、新候補でS4の再生成・別起動・Motifの個別停止とS2〜S4の範囲WAVの回帰を照合した。同じ修正候補でS5の参照・Buffer別WAV・別起動を照合した。S6の参照欠落・保存失敗・別起動後の復旧とWAVも照合し、GUI-07Bでは本体の操作幅・ピアノロールの高さと、最大化した子窓を閉じた後の再生対象を修正した。Timelineの拍線・選択・CCを原版画像に寄せ、横スクロール後の入力、保存とWAV／SMFを照合した。PropertiesとTransportは2文書でTab入力・取消し・保存先と、折返し・停止のWAV／SMFを照合した。Band子窓は表と格子を原版に寄せ、親のRoom・保存・再演奏を確認した。[Timelineの検証](../development/reconstruction-r7-timeline-2026-11-12.md) · [PropertiesとTransportの検証](../development/reconstruction-r7-properties-2026-11-12.md)。固定JUCEからクリーンビルドしたZIPを展開し、新規・編集・保存・別起動とS1〜S6の範囲WAVを照合した。R0の音響録音・聴取とR3の物理MIDI実機の確認が残る。[配布候補と対応表](../development/reconstruction-r7-distribution-2026-11-12.md)。[R7の共通画面とMute](../development/reconstruction-r7-gui-2026-11-12.md) · [R7のS2](../development/reconstruction-r7-s2-2026-11-12.md) · [R7のS3](../development/reconstruction-r7-s3-2026-11-12.md) · [R7のS4](../development/reconstruction-r7-s4-2026-11-12.md) · [R7のS5](../development/reconstruction-r7-s5-2026-11-12.md) · [R7のS6](../development/reconstruction-r7-s6-2026-11-12.md) · [本体と子窓の検証](../development/reconstruction-r7-frame-2026-11-12.md) · [現在の実施順序](#今後の実施順序)

本書は、先に作成した[現代的な音楽オーサリングツールの開発計画](macos-development-plan.md)に先行する実施計画である。まず原版に近い画面・操作・文書・音楽機能をMacで使える状態にし、その成果を土台に後でブラッシュアップする。採用したC++20＋JUCE 9＋CMakeは変更しない。

コミット `e48dba8d07ba373fe14b3741fbc44f5b54025c6b` の原版GUI調査を受け、R1〜R6に[原版GUIとの照合・実装工程](original-gui-fidelity-plan.md)を追加した。検証済みのAlign／Valid Startに続き、GUI-01の[Mac Release比較基準](../development/reconstruction-gui-baseline-2026-11-11.md)を採取した。GUI-02の[Segment作成とトラック追加](../development/reconstruction-gui-segment-creation-2026-11-11.md)をReleaseで保存・再読込まで確認した。続いて[View・Tree・文書整列](../development/reconstruction-gui-view-2026-11-11.md)のRelease照合を行った。[浮動PropertiesとProject再起動](../development/reconstruction-gui-properties-reopen-2026-11-11.md)をReleaseで確認した。[子窓の最小化・復元・最大化](../development/reconstruction-gui-mdi-2026-11-11.md)では、操作対象の切替とTimelineの選択保持をReleaseで確認した。[InfoのVersion／GUID](../development/reconstruction-gui-info-2026-11-11.md)では、参照更新と別プロセス再演奏を確認した。[SegmentタブのLengthとStart](../development/reconstruction-gui-start-length-2026-11-11.md)では、既存文書の取消し・保存・別プロセスでの開始位置と発音を確認した。[GUI-03のヘッダーとSequence Part](../development/reconstruction-gui-sequence-parts-2026-11-11.md)では複数表示、PChannel 2／10への入力、別プロセスでの復元と再演奏を確認した。[複数CCレーンと曲線](../development/reconstruction-gui-cc-2026-11-11.md)ではPBend／Expressionの同時表示、Resetの独立編集、Undoと別起動での復元、WAVを照合した。[鍵盤試聴と縦横ズーム](../development/reconstruction-gui-keyboard-2026-11-11.md)では右端維持とPart別表示の復元、停止中・Primary再生中のDLS試聴を確認した。[ノート操作・Snap・貼り付け](../development/reconstruction-gui-note-editing-2026-11-11.md)では両端・矩形選択と、Grid／None、Merge／Overwriteの保存値、文書別Undoを照合した。

[TempoとTimeSig](../development/reconstruction-gui-tempo-meter-2026-11-11.md)では、同拍内のCycle、6/8・3分割と5分割、取消し、別プロセスでの再演奏を確認した。GUI-04では[Transportの位置表示と停止](../development/reconstruction-gui-transport-position-2026-11-12.md)をReleaseで照合した。[Music TimeとClock Timeのループ](../development/reconstruction-gui-clock-loop-2026-11-12.md)では、両方式の端点、有限・Infiniteの再演奏、別プロセス復元、Barline停止を確認した。[Secondaryツールバー](../development/reconstruction-gui-secondary-toolbar-2026-11-12.md)は2 Segmentと1 Motifの同時発音、個別・一括停止と予約取消しを確認した。[演奏WAV収録](../development/reconstruction-gui-wave-capture-2026-11-12.md)はPrimaryとSecondaryのミックス、両端の無音、取消し、確定失敗と再試行をReleaseで確認した。[演奏MIDI収録](../development/reconstruction-gui-midi-capture-2026-11-12.md)は待機、両開始位置、PrimaryとMotifのSMF、停止時の保持音解除をReleaseで確認した。[内部演奏のMIDI収録](../development/reconstruction-gui-nested-midi-2026-11-12.md)ではStyle TrackとSegmentRefの発音・独立停止、Primary自然終了後の収録継続を確認した。[手動Primary Queue](../development/reconstruction-gui-primary-queue-2026-11-12.md)は有限ループ後の予約順、Bridge、Infiniteでの取消しをReleaseで確認した。[文書に保存したPrimary Queue](../development/reconstruction-gui-trigger-queue-2026-11-12.md)は明示指定とDefaultを再読込し、WAVとSMFで照合した。[Invalidation](../development/reconstruction-gui-invalidation-2026-11-12.md)の3モードをReleaseのWAV・SMFと仮想Core MIDIで照合した。[Secondaryの共有時計](../development/reconstruction-gui-shared-clock-2026-11-12.md)はテンポ・拍子の切替、PrimaryのみのStop、演奏WAV・SMFと別起動の範囲書き出しを照合した。[手動切替時の入れ子・Style](../development/reconstruction-gui-nested-invalidation-2026-11-12.md)のInvalidationをReleaseのWAV・SMFと仮想Core MIDIで確認した。[S2の統合Project](../development/reconstruction-gui-s2-2026-11-12.md)で編集・保存・別起動・再演奏を通し、変更をまたぐ予約と手動切替を照合した。[今後の実施順序](#11-次の具体的な作業と後続計画への接続)

## 1. 何を作るか

DirectMusic Producer 5.3.0.900を参照し、Project Tree、複数の内部編集窓、ツールバー、Transport、Timelineのstrip、Properties、Segment・Style・Band等の文書を持つアプリを作る。

「似た思想の新しいシーケンサー」から始める順序を変更し、**見た目と操作の構成が原版に近く、原版系の文書を扱い、編集結果をMacで実際に演奏できる近似版**を先に作る。画面だけの模型では完了にせず、編集・保存・再読込・再生の経路を各段階で閉じる。

Windows・原版の起動、DLL差替え、COM登録、Windows上の録音や同時比較は実施条件にしない。利用可能な資料とコードから不足を推定し、Macで検証可能な仕様として具体化する。原版の全バイト・全ピクセル・音色までの一致を証明したとは主張しない。

## 2. 今回の方針変更と既存計画の関係

| 項目 | 今回の先行再構築での扱い |
| --- | --- |
| 画面 | 原版の構成・密度・用語・編集窓・Propertiesを優先する。現代的なアレンジ画面やInspectorへの置換は後に回す |
| 文書 | Project／Segment／Style／Band／DLS等の概念とRIFF形式を早期から扱う。全てを新JSONへ変換してから編集する方式は先行版の基本にしない |
| 再利用 | 旧ソースの解析・文書・編集規則を小さい単位で抽出し、Win32 UIとDirectMusicの実行経路をJUCEへ置き換える |
| 時間 | 旧文書の768 PPQ、logical time、offset、group等を保持して扱う。先の計画にある新規960 PPQへ一律に丸めない |
| 再生 | 音楽上の挙動を近づける。OS Composer、GM.DLS、DMOを使えない部分は自前の生成・サンプラー・DSPで代替する |
| 評価 | 出典付きの再現仕様とMacの操作・保存・音声で判定する。原版の新しい動的観測を待たない |
| 近代化計画 | M0〜M5は後続用に保持する。R工程で完成した共通基盤は引き継ぎ、同じ基盤を二度作らない |

優先方針の記録は[採用判断0003](../decisions/0003-producer-reconstruction-first.md)。旧Windowsの全40責務や旧8受入をそのまま復活させず、機能群を漏れなく見渡す索引として利用する。

## 3. 根拠と推定の扱い

初期の資料一覧、既知の差分、小さな入力の所在・hashは[参照基準](../reference/directmusic-producer-macos-baseline.md)にまとめる。

根拠をO（原版の操作・撮影・保存の観測）、D（形式・静的資料）、L（このリポジトリの再構築実装）、I（推定・Mac向け補完）に分ける。調査コミットに含まれる原版の操作前後の画像はO、同梱Helpの図はDとして参照する。`legacy/windows/src/`は原版ソースではなくLである。ソース内の診断メニューや仮の配置を、原版の仕様としてそのまま移さない。

資料が足りない場合は、似た操作が一貫する最小の仕様をIとして決めて進める。判断ごとに、対象・根拠・選択した挙動・見直す条件を残す。追加資料が得られたら対象部分を更新できるようにするが、資料不足の解消を全作業の前提にはしない。

推定できるのは、例えば画像のないボタンの描き方、細かな間隔、Mac向けのキー割当、未解明の生成規則の近似である。不明なバイナリのoffset・長さを推測して原本を書き換えることはしない。既知部分だけを編集し、未知部分は保持し、必要なら文書の該当機能を読取専用にする。

## 4. 再現範囲と優先順

以下のUI番号は旧台帳との対応用であり、旧台帳の進捗・合否を引き継ぐものではない。

| 対象群 | 優先する再現内容 | 主な段階 |
| --- | --- | --- |
| UI01：Frame・文書 | 起動、新規／開く、Project Tree、複数内部窓、menu、toolbar、dirty、Properties、Window操作 | R1 |
| UI02・03：Segment／Timeline | Tempo・Time Sig・Sequence・Bands、Part、track追加、範囲選択、zoom、scroll、Segment設定 | R2 |
| UI13：Transport | Primary／Secondary、現在位置、先頭／cursor再生、即時／境界停止、Transition、Current Tempo、速度倍率、メトロノーム | R2〜R3 |
| UI05：Band | PChannel、program／bank、音量・pan、Band子窓、Segment・Styleの所有関係 | R4 |
| UI07：DLS | Instrument／Region／Wave、鍵盤・音域、PCM、loop、基本envelope、音色割当 | R4 |
| UI09のWave | 波形、sample位置、trim／loop、Segmentへの配置、試聴・書出し | R4 |
| UI04：Style | Pattern・Part・PartRef、共有、Variation、Groove、Motif、Band、Propertiesと試聴 | R5 |
| UI06：和声 | Chord、ChordMap、SignPost、節点・接続、演奏への反映 | R5 |
| UI09の残り | Command、Marker、Lyric、Mute、Param等のstrip編集と意味のある再生効果 | R3・R6 |
| UI08：AudioPath | PChannel・buffer・bus・send・効果の編集と基本ルーティング | R6 |
| UI10：Script | 文書・source・routine／変数の表示、保存、対応を限定した実行 | R6 |
| UI11：Container | 参照／埋込／alias、依存解決と保存 | R6 |
| UI12：ToolGraph | toolの順序・対象PChannel・parameter、対応する組込みtoolの実行 | R6 |
| UI14：補助機能 | StylePlayerを優先し、Farm等は資料で意味を特定できる試聴・操作から対応 | R5〜R6 |

Windowsのinstaller、registry、DLL構成、同梱CRT、ActiveX自体はMacへ再現しない。それらが担っていた文書管理や編集・再生の機能に対応付ける。AU／VSTホスト、クラウド、新しい制作方式の追加は、この先行版を成立させた後の計画へ戻す。

## 5. JUCEで原版へ近づける方法

### Frameと編集窓

アプリ内部の標準構成を、上部のmenu／toolbar、左側Project Tree、中央の内部編集窓、Properties、下部の状態表示とする。文書窓を最初からtabsだけに置き換えず、重ね表示、切替、Cascade／Tile、Close Allに対応する。

JUCEの`MultiDocumentPanel`を内部窓の第一候補にし、原版の配置やTileに不足する部分だけ専用のworkspace管理で補う。`ApplicationCommandManager`をmenu・toolbar・context menu・keyboardの共通入口にする。[MultiDocumentPanel](https://docs.juce.com/master/classjuce_1_1MultiDocumentPanel.html)、[ApplicationCommandManager](https://docs.juce.com/master/classjuce_1_1ApplicationCommandManager.html)。

Propertiesは原版に近いページ・項目・Tab順・確定／取消しを持たせ、選択に連動する共通のproperty sheetとして扱う。別文書への切替で未確定値やUndo対象が混ざらないようにする。Inspectorへの全面置換は行わない。

### 外観

専用のProducer向けLookAndFeelと共通の寸法・色・font設定を用意する。灰色の面、枠、押下状態、選択色、狭いtoolbar、stripの行高、鍵盤、グリッド、原版の英語ラベルを優先する。JUCE標準の現代的な見た目のままにしない。[LookAndFeel](https://docs.juce.com/master/classjuce_1_1LookAndFeel.html)。

アイコンは原版資料と意味を参考に、SVG／Path等で作り直す。Windows標準画像やMusicSym等が当然存在するとは考えず、利用できるfontと自作の記号で近づける。元の画像がない箇所を、原版画像から複製したとは記録しない。

初期の描画基準は1280×800の論理サイズを出発点にし、実際のclient領域、scale、font、pane幅を記録する。これは過去の96 DPI画面との物理pixel一致の宣言ではない。Retinaで文字が読め、拡大時やTile時にも入力欄と主要操作が隠れないようにする。

### Macで必要な差

外側のtitle barとOSのウィンドウ管理はMacへ合わせる。内容領域内のmenuを原版配置に近づけ、Macのグローバルmenuも同じcommand定義から生成して状態を一致させる。[MenuBarModel](https://docs.juce.com/master/classjuce_1_1MenuBarModel.html)。

原版のCtrl系ショートカットを可能な範囲で受け付け、Command系の標準操作も同じcommandへ接続する。Space、F11、Insert等はfocusとOS・keyboardの違いを考慮し、menuからも必ず操作できるようにする。実際の競合は割当表に記録し、OSの設定変更を動作条件にしない。

## 6. 文書と移植の構成

現在の`apps/desktop/`と4つの`modules/`をそのまま使う。別の巨大なcloneプロジェクトを新設せず、同じ製品基盤にProducer向けの文書・表示・再生を載せる。

| 配置 | 先行版での責務 |
| --- | --- |
| `apps/desktop/src/` | shell、workspace、timeline、editors、properties、appearance、commands等を機能に応じて追加 |
| `modules/formats/` | RIFF／JAZP／各文書codec、UTF-16LE、GUID、既知fieldの読書き、未知chunk保持 |
| `modules/project/` | Producer文書session、RIFFと編集モデルの対応、所有・参照・選択・dirty・履歴、複数ファイル保存 |
| `modules/music/` | OS非依存の時間、group、Note、logical位置、Pattern・Chord等の音楽モデル |
| `modules/engine/` | 文書からの再生プラン、Conductor相当の状態、内蔵サンプラー、MIDI、生成・tool・DSPの代替 |

既存のC++を新配置へ機械的にコピーして大量の`#ifdef`で通すのではなく、RIFFのメモリ処理、編集関数、モデルを選んで抽出する。Windows型は固定幅型へ、GUIDは明示的な16byte表現へ、文字列はUTF-8／UTF-16LEのcodecへ、ファイル処理はOS非依存の境界へ置き換える。COM／HWND／WinMMを新しい公開ヘッダーに出さない。

互換編集sessionでは、保持したRIFF木と元データを正本にし、既知fieldだけを編集する。型付きの音楽モデルはその投影として読み出し、commandを介して文書へ反映する。RIFFと別のモデルを無関係に編集して二重の正本を作らない。

新規文書も、既知の最小RIFFを生成して原版の文書概念へ揃える。`.pro`のJAZPと旧実装の独自DMPJを区別し、新JSONに`.pro`等の名前を付けて互換保存とは呼ばない。Mac独自のデバイス対応やworkspace情報は、原版文書を壊さないsidecarへ置ける設計にする。

旧入力を開いた場合は原本を保護し、作業コピーで保存・再読込を検証する。未知metadata、padding、group、共有Part、参照を保持し、既知field以外の予期しない差分を検出する。原版側で保存時に正規化されるとの記録がある部分と、Mac版の保持規則も区別する。

## 7. 実施段階

| 段階 | 主な到達点 | 前提 | 状態 |
| --- | --- | --- | --- |
| **R0：基準と移植実証** | 仕様の出発点、JUCE最小アプリ、RIFF往復、最小の発音経路 | 現在の資料・配置 | 実装・検証中。R0-01〜03実施。R0-04の実出力の照合が残る |
| **R1：Producerの外枠** | Project Tree、menu、toolbar、内部文書窓、Properties、Project開閉 | R0 | Segmentを対象にNew Files・所有・履歴・保存・取消し・窓操作を確認。他文書factoryは該当段階で拡充 |
| **R2：Segment／Sequence** | 原版に近いTimelineで音符・Tempo・拍子・Band参照を編集し、保存・発音する | R1 | 主要編集、追加トラック、範囲・矩形選択、Info・loop・group、拡大・縮小窓をReleaseで確認。選択切替を修正し、保存・再読込・演奏を照合。統合回帰はR7 |
| **R3：Conductor／Transport** | primary・現在位置・境界・loop・MIDI・tempo等の操作と演奏をつなぐ | R2 | Transport・SMF・Core MIDIの仮想機器／基本録音を確認。Secondaryの独立停止とDirect／Bridge Transitionを接続。Play Markerの境界、Boundary設定と既定起動、Align／Valid Startを接続。Control Secondaryの有効区間で共有テンポを確認。共有拍子とGridの境界を接続。演奏のWAVとMIDI収録を確認。MIDIにはStyle Trackの生成Pattern、SegmentRefの内部SecondaryとPrimary自然終了後の演奏を含む。手動Secondaryの連続テンポ追従とPrimary単独停止をReleaseで照合。S2の境界再生を受入済み。GUI-04Cの補助表示と演奏設定を照合済み。GUI-04Dの準備時間、Controlling Segment・Cut Off、Bookmarksを照合済み。物理MIDI実機と音響照合が残る |
| **R4：Band／DLS／Wave** | 楽器・音源・波形の編集と、実際の発音・配置 | R2〜R3 | 代表制作経路を受入済み。Bandの鍵盤範囲・移調、DLSの編集・PCM試聴とMIDIモニター、Wave文書・配置・書き出しを接続。DLS＋Waveの同時再生・保存・復元、Wave配置の複数選択・一括移動／切り取り／貼り付け・Part編集・Variationの手動切替とロック・自動選択、Wave／DLS間のPCM挿入・文書変換とループ補正、波形の拡大・水平スクロール・ゼロ交差・終端探索・連続Clone、PCMのストリーミング、400秒のWAV・バックグラウンド取消しを確認。原版GUI照合ではBand子窓と埋め込みBandの保存を確認した。打楽器鍵盤・外部DLS参照・Style所有と発音境界まで照合した。GUI-05CでS3の制作・保存・再演奏を同じProjectで確認した。Wave TrackのPart／LayerとVariationを照合済み。項目Propertiesの基本編集・再演奏と欠落時のOpen Waveを照合した。Treeからの配置と参照先変更を照合した。両時間方式の時刻欄とLoopのSamples、S3の保存・別起動・再演奏を確認した。GUI-05CのDLS Conditionsを試聴へ接続し、R7でS3の回帰を行う |
| **R5：Style／和声** | Pattern・Variation・Motif・ChordMapと近似生成・試聴 | R3〜R4 | S4の基本経路を受入済み。Pattern／Variation、Chord／ChordMapの鍵盤、Part独立化、Band変更をStylePlayerと試聴に接続した。Motifを重ねて個別停止し、seed・規則版を保存したProjectを別プロセスで再生成・再演奏した。Style DesignerとMotifの3タブ・別起動・重ね再生を原版資料と照合した。Pattern／Style Track、Compose Chords、反復Variationと後続BandをReleaseで照合した。S4の編集・和声生成・Motifの個別停止と別起動を同じProjectで受入済み。R7で回帰を行う |
| **R6：残りの編集・実行** | AudioPath、時間付きtrack、Script、Container、ToolGraph、補助機能 | 関係するR2〜R5 | 代表経路を受入済み。Commandの追加・移動・削除・Propertiesと、StylePlayerによるPattern選択・演奏・別プロセスでの復元を確認。MarkerとLyricを編集・保存し、Markerでの切替と歌詞表示を再演奏で確認。Muteの拍編集と再割当、ParamのVelocity Tool、SegmentRefのSecondary SegmentとMotif、Primaryの置換、Style Trackの配置とControl Secondaryの共有テンポ・Mute・Chord・Command・拍子を再演奏・WAV書き出しで確認。AudioPathの編集、埋め込み、音量・Send・残響・停止をReleaseで確認。Script Trackの起動・停止をCore Audio callbackとWAVで照合。S5・S6の参照とBuffer別収録、失敗・別起動後の復旧、Farm相当の試聴を確認した。[対応範囲](../development/reconstruction-r7-distribution-2026-11-12.md#s1s6の対応) |
| **原版GUIとの照合** | 画像と操作記録から確認した差の修正、保存・再生の回帰 | 対応するR1〜R6の実装 | GUI-01採取済み。GUI-02のSegment作成、Viewと表示復元、Treeの対象切替、上下／左右／Cascadeを確認。浮動PropertiesとProject／Timelineの別起動復元を確認。子窓の最小化・復元・最大化、2文書の切替と演奏の継続を確認。InfoのVersion／GUIDと参照整合性を確認。SegmentタブのLengthとStartの保存・再読込・再演奏を確認。GUI-03のヘッダー・ルーラー選択、Sequence Partの開閉・追加と再読込を確認。PBend／Expressionの同時表示、曲線とReset、Undo・別起動・WAVを確認。鍵盤試聴、Part別縦ズーム、横ズームの右端維持と表示復元を確認。ノート両端・矩形選択、Grid／Noneの保存値、Merge／Overwriteと文書別Undoを確認。Tempoの同拍内選択、6/8のGrid、保存・別起動・WAVを確認。GUI-04のElapsed／Offset、横追従、有限ループ、即時／Barline停止を確認。Clock Time・Music Timeの端点、Infinite・Barline・別起動を確認。Secondaryの複数枠・独立停止・Primaryの一括停止を確認。演奏WAVと、Style Track・SegmentRefを含む演奏MIDIを確認。残る境界・補助表示の検証へ進む。[作業順と受入条件](original-gui-fidelity-plan.md) |
| **R7：統合・近似版の確定** | 代表作品での全経路、制限一覧、Macで再現可能な配布物 | 対象R1〜R6、GUI-01〜06 | 配布候補を照合済み。クリーンビルドしたarm64のZIPを展開し、新規Project・編集・保存・別起動・再演奏、S1〜S6の範囲WAV、破損入力からの復帰を確認した。基準候補の10分と展開後の600秒設定（実測599.939秒）は、いずれもcallback処理超過0件。[配布候補と対応表](../development/reconstruction-r7-distribution-2026-11-12.md)。[共通画面とMute](../development/reconstruction-r7-gui-2026-11-12.md) · [候補の記録](../development/reconstruction-r7-candidate-2026-11-12.md) |

R1の終了で画面の骨格、R3で中核の制作・演奏、R5でStyleを含むProducerらしい制作をそれぞれ一度閉じる。全編集画面が揃うまで発音・保存の統合を延期しない。R6の独立した機能は、前提が整ったものから順序を調整できる。

### R0：参照基準と移植実証

| 作業ID | 実施内容 | 終了条件 |
| --- | --- | --- |
| **R0-01** | 初期参照索引を基に、Frame／Project／Segment／Sequence／Transportの画面状態・操作・保存・再生仕様と推定項目を整理する | O／D／L／I、採る仕様、対象の試験を記録。欠けた資料には仮仕様を置き、未入手素材を全工程の障害にしない |
| **R0-02** | 固定commitのJUCEを導入し、macOS presetから最小`.app`を構築する | Debug／Releaseで実ソースをコンパイルし、起動・表示・正常終了。利用条件・取得手順を記録 |
| **R0-03** | RIFFメモリ処理、UTF-16LE、GUID、最低限の文書識別・参照解決を抽出する | 保存済みのJAZP／DMSG／DLSと合成入力を読み、無変更の往復保存が一致。破損入力で元状態を保つ |
| **R0-04** | Sequenceの少数音符とDLS内PCM／合成音を再生プランへ変換し、JUCE経由で発音する | 時刻・音高・Note Offをオフラインで検査し、Core Audioの実出力・Stop・再開を確認 |

現在の3つの旧試験入力は参照基準に記載したものを使用する。旧パスが解決しない場合は対応先を明示し、原本を保持した作業コピーと合成入力で進める。R0の時点で旧Project全仕様やDLS全articulationを演奏可能にする必要はない。

実施済みの仕様は[初期仕様](../architecture/producer-reconstruction-spec.md)、ビルド・16件の試験とcallback上の発音結果は[実装・検証記録](../development/reconstruction-progress-2026-11-10.md)を参照。callbackへ渡した音声と、録音・聴取した音を区別する。

### R1：Frame、Project、内部文書窓

| 作業ID | 実施内容 | 終了条件 |
| --- | --- | --- |
| **R1-01** | Producer向け外観、menu、Standard／Transport／Options toolbar、Project Tree、状態領域を作る | 原版由来と推定の部品を区別し、基準サイズの画面が揃う。旧診断用menuを通常の入口へ混在させない |
| **R1-02** | New／Open／Save Project、New Files、文書factoryと参照解決を接続する | JAZP projectと対応文書がTreeへ現れ、新規文書の所有・命名・dirty・保存・取消しが成立 |
| **R1-03** | 内部文書窓、Properties、Window一覧、Cascade／Tile／Close Allと共通commandを接続する | Treeから文書を開け、窓・選択・Propertiesの対象が一致。閉じた文書と再生対象の寿命を分離して管理 |

受入は「Project作成→Segment追加→Treeから開く→Properties表示→窓を並べ替える→保存→終了→別プロセスで再読込」。未実装commandは無効状態と理由が分かるようにし、操作したように見せて成功扱いにはしない。

### R2：Segment、Timeline、Sequence

| 作業ID | 実施内容 | 終了条件 |
| --- | --- | --- |
| **R2-01** | Tempo／Time Sig／Sequence／Bandsのstrip、Part鍵盤、グリッド、zoom／scroll、範囲・再生cursorを作る | 既知の行順・ラベル・1半音scroll等を反映。表示順のために保存データを無断で並べ替えない |
| **R2-02** | 音符・CC、選択、挿入・削除・移動・長さ、snap、コピー／貼付け、Quantize、Velocity、Propertiesを接続する | menu・context menu・keyboardが同じ編集へ届き、Undo／Redoと保存結果が一致。logical位置とoffsetを保持 |
| **R2-03** | Segmentの長さ・開始・loop・Info等のProperties、track追加、文書別の状態を接続する | 代表のProperty変更・取消し・履歴・保存・別プロセス復元を確認。文字入力時のSpaceやfocusを壊さない |
| **R2-04** | 編集済みSequenceとTempo・拍子を最小Conductorへ接続する | 音符入力→試聴→発音中Stop→編集→Undo／Redo→保存→再起動→同じ演奏が成立 |

R2では見た目だけのピアノロールを完了にしない。原版資料の具体的な差分を対象にし、Note Propertiesの「Belongs to Beat」等も制作上の意味と結び付ける。

### R3：Transport、時間、MIDI

| 作業ID | 実施内容 | 終了条件 |
| --- | --- | --- |
| **R3-01** | primary文書登録、再生session、開始位置、loop、Current Tempo、速度倍率を接続する | primaryなし・Tempoなし・文書窓close等の状態を区別し、表示と発音が同じ文書を指す |
| **R3-02** | cursor／先頭再生、即時／境界Stop、Segmentの境界設定、メトロノーム・count-inを接続する | 長い発音の途中停止、境界・loop・再開を実音と時刻で確認。primary／secondaryの対応範囲も記録 |
| **R3-03** | MIDI機器選択、入力・echo、基本録音・出力、SMF入出力を接続する | 仮想MIDIで時刻と音符を検証し、利用可能な実機でも確認。切断・再接続・Panicで音符が残らない |
| **R3-04** | Secondaryの境界開始・個別停止、PrimaryのDirect／Bridge TransitionとQueueを接続する | 音声callbackのsample位置、他方の再生継続、橋渡しの単一passと切替先のStart、予約の取消しを照合。共有clock・自動編曲の近似範囲は[実装記録](../development/reconstruction-r3-secondary-transition-2026-11-11.md)に記す |
| **R3-05** | Wave/MIDI Export Toolbarで、演奏しながら音声とMIDIを収録する | WAVの手動開始・終了、MIDIの演奏待ち・演奏停止と2種類の開始位置、取消しと書き込み失敗をReleaseで検証する。範囲WAV書き出しと文書のSMF入出力も回帰する。[GUI-04の受入](original-gui-fidelity-plan.md#gui-04の区切り) |

発音時刻はsample clockを基準にする。元の32bit時計やlogical／physicalの意味は文書境界で保持し、計算・長時間の再生は必要な64bit表現へ展開する。境界演奏で資料が足りない条件は、Beat／Bar等の規則をIとして固定し、複雑な条件を実装済みと偽らない。

### R4：Band、DLS、Wave

| 作業ID | 実施内容 | 終了条件 |
| --- | --- | --- |
| **R4-01** | BandのPChannel、program／bank、pan／volume、鍵盤範囲、子窓・Propertiesを移植する | Segment／Style所有の区別と音源割当を保持し、編集・保存・履歴・発音がつながる |
| **R4-02** | DLSのInstrument／Region／Wave、PCM、loop、基本envelopeと内蔵サンプラーを接続する | 既知PCMとRegionから正しい音高・音域・loopで演奏し、Wave文書との相互コピー・編集・保存・再読込で参照を保持する |
| **R4-03** | Wave文書・波形の拡大と選択・PCM切り取り／貼り付け・trim／loop・Segment配置と音声書出しを接続する。Wave項目のPropertiesとTreeからの配置を原版Helpに沿って整える | sample位置と音楽位置を区別し、MIDIと同じTransportで再生する。指定範囲の書出し、項目の編集・参照・別起動での再演奏を確認する。[Wave項目と参照配置](original-gui-fidelity-plan.md#gui-05cの次の区切りwave項目と参照配置) |

JUCEの汎用サンプラーをDLS全対応とは扱わない。PCMと既知のRegion・loop・envelopeを内部音源へ変換し、非対応articulation等は保持・通知する。GM.DLSがMacに存在すると仮定せず、同梱可能な音源または内蔵音源へ明示的に対応付ける。

### R5：Style、Pattern、Motif、和声

| 作業ID | 実施内容 | 終了条件 |
| --- | --- | --- |
| **R5-01** | Style／Pattern／Part／PartRef／Variation／Groove／Bandの文書と編集を移植する | 新規・共有・複製・独立化の意味を保持し、原版に近い編集入口から保存・復元できる |
| **R5-02** | Chord／ChordMap／SignPostのイベント・節点・接続・Propertiesを接続する | 表示・選択・編集と保存結果が一致し、基本的な和声変換へ反映される |
| **R5-03** | Pattern選択、Variation、Command、和声追従、Motif起動、StylePlayerを近似実装する | 2Pattern・和声変更・Variation・Motifを含む短い曲が演奏され、seedと規則版を保存して再現できる |

Windows Composer呼出しをMacへ移すことはできないため、旧実装の接続と形式知識を基に、音符列を生成する処理を新設する。まずVariation mask、Groove範囲、Part共有、コードに応じた音高、境界起動等を限定して実装し、原版と同じ生成アルゴリズムとは呼ばない。

R5では、原版に近いStyle／Patternの操作から試聴し、Bandを変更し、Motifを重ね、停止・再開・保存・再起動で設定と演奏を復元できることを確認する。GUI-05D・Eは[Styleと和声の受入手順](original-gui-fidelity-plan.md#styleと和声の受入手順)で照合し、S4に含める。生成結果を通常のSequenceへ固定する機能も、近代化段階へ渡す接点として用意できる。

### R6：残りの編集と実行の接続

| 作業ID | 実施内容 | 終了条件 |
| --- | --- | --- |
| **R6-01** | Marker／Lyric／Mute／Command／Param／SegmentRef等をTimelineへ接続する | 時刻付きの編集・Properties・履歴・保存と、対応する通知・演奏効果を確認 |
| **R6-02** | AudioPathの経路・buffer・bus・send・効果を移植する | 既知の経路を実際にレンダリングし、音量・Send・停止・残響・Buffer別FileOutputを確認する。Bus編集は保存・別起動・演奏で照合する。Windows DMOを対応する内部DSP・収録経路へ写す。[Bus編集の結果](../development/reconstruction-r7-audiopath-buses-2026-11-12.md) |
| **R6-03** | Container／ToolGraphの参照・埋込・alias・順序・parameterを接続する | 文書の保存復元と、対応する組込みtool・参照解決が動作する。任意のCOM toolを実行できるとは扱わない |
| **R6-04** | Script文書、source・routine・変数、既知の試聴手順と補助機能を接続する | source編集と保存を成立させ、対応する実行範囲を決める。実行対象ではない文を黙って飛ばして成功にしない |

ScriptはVBScript等の文書を保持する。MacではActive Scriptingの代わりに、記録されたサンプルで必要な構文・演奏操作の限定実行を検討する。完全な言語実装が不要な操作は内部のイベント制御へ対応付けるが、別の言語へ黙って読み替えない。編集のみ・限定実行・非対応の境界を明示する。

R6は文書editorだけ、またはデータ保持だけで全runtime互換とは判定しない。機能群ごとに文書・UI・実行の到達点を別々に示す。複雑なDSPや未解明のScript動作は残差として記録し、対応済みの制作経路を妨げない。

### R7：統合と近似版の確定

| 作業ID | 実施内容 | 終了条件 |
| --- | --- | --- |
| **R7-01／GUI-07A** | 代表Projectで所有・履歴・保存・別起動を通す。S4はStylePlayerの操作を修正して再開し、S5・S6の通常と復旧までを統合候補で照合する | RIFF・参照・文書状態を保持し、元入力を変更せず再現できる。候補のSHA-256とS1〜S6の結果を結ぶ |
| **R7-02／GUI-07B** | 原版の撮影状態と揃え、本体・子窓の密度、Timelineの描画と選択、Propertiesの入力順、Bandの子窓を詰める。実音・負荷・取消し・破損入力・機器不在も横断確認する | 修正前後の画面、入力、保存・再演奏の結果が原版ケースからたどれる。制作に影響する差を修正し、採用する近似の影響と再確認条件を示す。[作業と受入条件](original-gui-fidelity-plan.md#優先して詰める差) |
| **R7-03／GUI-07C** | 固定依存からのクリーンビルド、Mac配布物、利用手順、機能別の対応表を作る | 配布する候補で、対象Macの起動・編集・保存・別起動・再生と、修正した経路の回帰を確認する。利用時の制限と検証範囲を後続計画へ引き継ぐ |

## 8. 代表的な受入シナリオ

| シナリオ | 操作と確認 |
| --- | --- |
| **S1：原版らしい制作の入口** | New Project→New Segment→Treeで展開→内部窓を開く→Properties→Tile／Cascade→保存・終了・再読込 |
| **S2：SequenceとTransport** | Tempo／Time Sig／Sequence／Bandsを確認→音符・CCを編集→snap／Quantize→Undo／Redo→current cursor再生→即時Stop／境界Stop→loop→再開→Secondaryを重ねて個別停止→Transition。WAVとMIDIの演奏収録を行い、PCMとSMFの開始・終了を照合する |
| **S3：Band・DLS・Wave** | Sequence PartまたはBands行からBand子窓→PChannelと音色割当→Region／PCM／loop編集→DLS Conditionsで試聴先を切り替え、鍵盤の発音を確認→TreeからWaveを配置→配置項目のPropertiesで範囲・ループ・Variationを編集→保存・終了→別起動で参照・試聴先・再演奏を確認。[DLS Conditionsの受入](original-gui-fidelity-plan.md#補助表示と試聴設定の受入) · [Wave配置の受入](original-gui-fidelity-plan.md#gui-05cの次の区切りwave項目と参照配置) |
| **S4：Styleと和声** | Style DesignerでPattern／Motifを選択→Motifの3タブで開始・ループ・境界を設定→Part共有・独立化→Variation／Groove→内蔵Patternと外部Style参照で編集先を確認→ChordMap／SignpostとCompose Chords→StylePlayer→Motifの重ね再生と個別停止→保存・別起動・再演奏。[GUI-05D・Eの受入](original-gui-fidelity-plan.md#styleと和声の受入手順) |
| **S5：参照と拡張実行** | 同じProjectでContainer aliasとLocate in Tree→Script Routineとメッセージ→ToolGraphの順序とPChannel→AudioPathのSendとBuffer単位のFileOutputを通す。時刻付きトラックの通知と発音を照合し、保存・別起動後に再演奏する。[S5・S6の操作と受入](original-gui-fidelity-plan.md#s5とs6を同じprojectで通す) |
| **S6：失敗と復旧** | S5の作業コピーで欠落参照、対応外Tool、実行エラーと取消しを試し、復旧後に再演奏する。不正RIFF、未知chunk、保存失敗、機器切断、文書窓close・アプリ終了を試し、既存データと発音状態を保護する。[S5・S6の操作と受入](original-gui-fidelity-plan.md#s5とs6を同じprojectで通す) |

S1はR1、S2はR2〜R3、S3はR4、S4はR5、S5はR6で成立させ、R7で再度組み合わせる。実装していない部分を空の成功操作で埋めない。

## 9. Mac上での検証と完成の判定

### 外観・操作

各画面について、根拠付きの構成・label・操作・無効状態を仕様表にする。原版GUI調査に画像がある場合は、ケースIDと画像を示し、Macで同じ状態を開いた画像・操作列を保存する。pane・toolbar・strip・Properties・選択・focusを比較する。[比較方法](original-gui-fidelity-plan.md#比較の記録と完了条件)

原版画像の実体がない部分は、O／D／LとIから作ったMacの基準画像を固定して回帰検査する。この画像差分はMac版の退行検出用であり、原版とのpixel一致の証拠ではない。外側のMac title bar、font rasterization、Retinaの差は内容領域の配置・操作と分けて扱う。

### データ・演奏

RIFFの無変更往復、対象fieldだけの変更、未知chunk／padding／参照保持、履歴、別プロセス復元を検査する。UTF-16LE、GUID、signed offset、group、共有Part、異なる拍子とtempoの境界を重点対象にする。

オフラインでは既知の音符・PCMを使ってsample位置、音高、音量、loop、Stop後の状態を測る。Core Audio実出力、Core MIDI送受信、UI操作は別に確認する。内蔵音源のsample位置は誤差1 sample以内を出発点にし、外部MIDIや近似DSPには別の許容範囲を記録する。

R3以降は48 kHz／256 frames、8 MIDIトラック・64同時発音の内蔵音源を基準負荷とし、10分の再生・編集で計測上の締切超過0件を目標にする。機種・OS・音源・bufferと計測方法を記録し、未測定の目標と実績を区別する。

### 機能別の状態

各機能は、文書、UI、演奏・実行について「実装」「近似」「文書のみ」「未対応」を分け、Macでの検証結果を付ける。これとO／D／L／Iの根拠区分を組み合わせて表示する。旧試験数やAPI成功だけで原版互換の達成率を出さない。

R7では、R1〜R5の中核シナリオが動作し、R6の各文書editorと基本の接続経路を確認する。GUI-02〜04の主要な作成・編集・演奏操作をReleaseで受け入れ、GUI-05〜06の制作経路を代表Projectで確認する。機能別の対応表には、[比較する画面と操作列](original-gui-fidelity-plan.md#releaseで最初に揃える比較ケース)ごとに原版の根拠、Macで確認した結果、残る差と影響を記録する。主要操作へ到達できない、別の文書が変わる、保存・再読込や発音が壊れる差は該当工程で解消する。実行範囲・近似DSP・生成規則・Script制限も記載する。

Windowsでしか確認できない事柄を、新しい検証待ちの必須ゲートにはしない。Macで決めた仕様への適合と、どこまで原版資料に沿っているかを説明できることを、この先行版の完了条件とする。

## 10. 作業の進め方と見直し

各R作業IDを、出典確認→仕様の仮決定→抽出／実装→関連試験→本体操作→保存・再起動→必要な実音までの単位で進める。調査だけが続く場合は、未確定事項をIに切り替え、小さな制作経路を先に閉じる。

毎回全旧試験を移植する必要はない。関係する編集・形式の試験からOS非依存のケースを作り、実装に有用なものを新しい`tests/`へ採る。Windows専用試験や旧WASAPIの環境問題を、Macの作業停止条件にしない。

現行の仕様は`docs/architecture/`、根拠・推定は参照基準と対象仕様、節目の結果は`docs/development/`へ保存する。大きな録音・画面・実行ログは`local/evidence/`、小さな合成入力は`tests/fixtures/`へ置く。

段階表の状態は実際の結果に合わせて更新し、問題を見つけた箇所だけを戻して確認する。人員と期限は未指定のため固定日程は置かず、R0・R2で実績から粒度と見積もりを見直す。原版に近い制作経路を失う大きなUI変更は、この先行版の途中では優先しない。

## 11. 次の具体的な作業と後続計画への接続

### GUI照合の監査と再開点

UIF-09-09で第8節の完了判定を監査した。固定候補でのS1〜S6、修正候補でのProject読み込み・S5／S6の再試験を照合した。監査時点では原版資料に全数の目視記録が揃わない14文書と、個別操作の残件があった。その後のUIF-01-03で子窓整列を受け入れた。旧UIFの再開点はUIF-01-04とし、当面はWindows重点調査を先に反映する。[UIF-09-09の監査結果](../development/ui-fidelity-uif-09-09-2026-11-19.md) · [UIF-01-03の記録](../development/ui-fidelity-uif-01-03-2026-11-20.md) · [Windows重点調査の反映計画](macos-windows-gui-followup-5a6974aa-plan.md)

| 作業 | 引継ぎ |
| --- | --- |
| GUIの未照合・保留 | 各文書の画像IDと受入理由を台帳に追記する。代表導線と保存・演奏の差を直した候補で、影響した操作を再試験する。[資料台帳](macos-original-gui-source-register.md) |
| 独立した再構築作業 | R3／R6の残る起動条件、SMF format 2／SMPTEのnative変換などの未接続項目は、既存のR工程と開発環境の記録に保持する。近代化には成立した起動・編集・保存・演奏の基盤を引き継ぐ。[開発環境と対応範囲](../development/building.md) · [後続の近代化計画](macos-development-plan.md) |
| 対応機器での未検証項目 | R0-04の実音の録音・聴取、R3-03の物理MIDIでの入出力、切断・再接続とPanicを、該当環境で確認する。[R0の確認条件](#r0参照基準と移植実証) · [Core MIDIの照合記録](../development/reconstruction-r3-core-midi-2026-11-11.md) |

### 今後の実施順序

以下は一時中断までのR0〜R7の作業順と実績。S1〜S6の統合候補と原版調査の追試項目は[旧UIF計画](macos-original-gui-refinement-plan.md)へ引き継いだ。GUI照合を終えた時点で、未検証項目と残作業から再開点を決める。[GUI-07A〜Cの照合順](original-gui-fidelity-plan.md#最終releaseの照合順)

S3のBand／DLS／Waveは、制作、Treeからの配置と参照先変更、両時間方式の編集、別起動とWAV照合まで受入済み。R5ではStyle Designerの新規状態・一覧・Tree連動と、Motifの3タブ・保存・重ね再生を確認した。内蔵PatternはSegmentのTimeline／Treeから作成・編集・保存し、別起動後のBand切替をWAVと照合した。外部Styleの割り当て・取消し、Band／Tempoと固定Seedの保存・別起動を照合した。ChordMap／SignpostとCompose Chordsは警告・生成・Undo／Redoを確認し、両演奏経路の別起動と和声変換をWAVで照合した。Style Trackの反復Variationと後続Bandは、固定Seedでの10秒のループ収録・別起動・範囲WAVで照合した。[S4の統合受入](../development/reconstruction-gui-s4-2026-11-12.md)では、同じProjectで共有Part・和声生成・重ね再生・別起動を確認した。GUI-06Aでは同じSegmentの4トラックを編集し、保存・別起動と再演奏を確認した。Helpに基づくParameter Controlの追加と曲線も、別起動の再演奏とWAVまで照合した。Segment TriggerとScript Trackは参照選択・時刻・Boundary・別起動の再演奏を同じProjectで照合した。GUI-06BのAudioPath Designerは4列・Palette、効果順とSend、保存・別起動のミックスWAVを照合した。同じProjectで2バッファのFileOutputも収録した。Containerの3一覧、設計用・実行用の保存、別起動後の参照復旧を確認した。ToolGraph DesignerではPChannel割当と列順、Parameter Controlの対象と別起動のWAVを照合した。Script DesignerとMessage Windowは保存・別起動とScript Trackのエラー後の再演奏まで照合した。Helpの閲覧履歴・検索と編集への復帰を照合した。[Helpの検証](../development/reconstruction-gui-help-2026-11-12.md) · [Script Designerの検証](../development/reconstruction-gui-script-designer-2026-11-12.md)[ToolGraphの検証](../development/reconstruction-gui-toolgraph-2026-11-12.md) · [Containerの検証](../development/reconstruction-gui-container-2026-11-12.md) · [FileOutputの検証](../development/reconstruction-gui-file-output-2026-11-12.md) · [AudioPath Designerの検証](../development/reconstruction-gui-audiopath-designer-2026-11-12.md) · [Parameter Controlの検証](../development/reconstruction-gui-parameter-2026-11-12.md) · [GrooveとLyric](../development/reconstruction-gui-groove-lyric-2026-11-12.md) · [Marker・Muteと4トラックの検証](../development/reconstruction-gui-marker-mute-2026-11-12.md) · [反復と後続Bandの照合](../development/reconstruction-gui-style-repeat-2026-11-12.md) · [Compose Chordsの照合](../development/reconstruction-gui-compose-chords-2026-11-12.md) · [外部Styleの照合](../development/reconstruction-gui-style-track-2026-11-12.md) · [内蔵Patternの照合](../development/reconstruction-gui-embedded-pattern-2026-11-12.md) · [Motifの照合](../development/reconstruction-gui-motif-properties-2026-11-12.md) · [S3の統合照合](../development/reconstruction-gui-wave-time-s3-2026-11-12.md) · [Style Designerの照合](../development/reconstruction-gui-style-designer-2026-11-12.md) · [Styleと和声の受入手順](original-gui-fidelity-plan.md#styleと和声の受入手順)

Script DesignerとHelpに続き、同じProjectでS5の保存・別起動・収録、S6の失敗と復旧を照合した。UI01の全表示で差があった3段のうちOutput Statusを受け入れ、メトロノームとMIDI設定も6/8のカウントと別起動まで確認した。BookmarksはS2の枠別試聴と再演奏で受け入れた。DLS ConditionsはS3の同じ鍵の試聴先別PCM、条件の保持と別起動で受け入れた。[検証記録](../development/reconstruction-gui-dls-conditions-2026-11-12.md)。R7では9段の全表示と代表Projectの操作を最終Releaseで通し、残差と対応範囲を確定する。[原版GUI調査索引](../../legacy/windows/docs/analysis/original-gui/README.md) · [作業ごとの原版資料と受入](original-gui-fidelity-plan.md#残作業)

| 順 | 作業 | 次へ進む時点の成果 |
| --- | --- | --- |
| 1 | **R3／GUI-04Bの境界再生（受入済み）** | 同じProjectで音符・CCの編集、保存・別起動と再演奏、ループ後のQueue、変更前に予約したBeat開始・Bar停止、Primaryだけの停止、手動切替の3モードをReleaseで照合した。StyleとWave、演奏収録と範囲書き出しをWAV・SMF・仮想MIDIで検証した。[S2の受入記録](../development/reconstruction-gui-s2-2026-11-12.md) |
| 2 | **R1〜R3／GUI-02A・03A・02Bの共通操作** | GUI-02AでPChannel 10を展開し、通常2段・Synth追加・現行全段、狭い幅の行送りと別起動のView・Part復元を確認した。GUI-03Aで拍線と入力位置、複数CCとノートの選択・ドラッグ・取消し・Undoを確認した。GUI-02Bで2文書の編集・Properties・Transportの対象、Save Asと閉じる分岐を確認し、埋め込みと外部参照を含む文書を別起動で再演奏した。追加した補助ツールバーはGUI-07の全表示で共通画面と照合する。[ツールバーの実測](../development/reconstruction-gui-toolbar-density-2026-11-12.md) · [Timelineの実測](../development/reconstruction-gui-timeline-gestures-2026-11-12.md) · [2文書・保存・参照復元の実測](../development/reconstruction-gui-document-close-2026-11-12.md) · [共通操作の受入](original-gui-fidelity-plan.md#共通画面と文書操作の追加照合) |
| 3 | **R4／GUI-05CのWave編集と配置（受入済み）** | Wave項目の4タブとEnd／Length固定、欠落時のOpen Waveを確認した。Treeからのドロップと参照先変更を保存・別起動・WAVで照合した。両時間方式の時刻欄とLoopのSamplesを接続した。S3の通常操作を一巡し、別起動の無変更保存とWAV・発音位置を確認した。[Wave時刻欄とS3の統合照合](../development/reconstruction-gui-wave-time-s3-2026-11-12.md) · [Wave項目と参照配置](original-gui-fidelity-plan.md#gui-05cの次の区切りwave項目と参照配置) |
| 4 | **R5／GUI-05D・EのStyleと和声（受入済み）** | GUI-05DはMotifの3タブ、保存と別起動、PrimaryへのBeat起動と個別停止をWAVと照合済み。GUI-05Eの内蔵Patternは作成、親Segmentへの保存、別起動とBand切替を確認済み。外部Styleは参照の設定と取消し、Seed、Band／Tempo、別起動と2 Patternの再演奏を確認済み。ChordMap／SignpostとCompose Chordsでは警告、生成、別起動と和声変換を照合済み。Style Trackの反復Variationと後続Bandは、固定Seedのループ収録と範囲WAVで照合済み。同じProjectで共有Partの独立化と編集先、和声生成、Motifの重ね再生と個別停止を確認した。別起動の再生成で保存7ファイル、再演奏でPrimary先頭20秒のPCMが一致した。[S4の統合受入](../development/reconstruction-gui-s4-2026-11-12.md) |
| 5 | **R6／GUI-06A・BのトラックとAudioPath（照合済み）** | 同じSegmentの4行と `cmnd`・`lyrt`・`MARK`・`mute`／`mutu`、別起動後のTransitionと消音を照合済み。Parameter ControlはStage・Object・Parameterの候補切替、Draw Curve、保存・別起動・WAVを照合済み。Segment Trigger／Script Trackは参照設定・取消し、保存・別起動の再演奏を照合済み。AudioPath Designerは効果の挿入・順序・Sendの変更、別起動のミックスWAVを照合済み。保存した2バッファを同時に収録し、2回の演奏と無音区間、ミックスWAVを独立に照合した。[FileOutputの検証](../development/reconstruction-gui-file-output-2026-11-12.md) · [AudioPath Designerの検証](../development/reconstruction-gui-audiopath-designer-2026-11-12.md) · [Marker・Muteと4トラックの検証](../development/reconstruction-gui-marker-mute-2026-11-12.md) · [Parameter Controlの検証](../development/reconstruction-gui-parameter-2026-11-12.md) · [Segment TriggerとScript Trackの検証](../development/reconstruction-gui-timed-events-2026-11-12.md) · [4トラックとHelpの受入](original-gui-fidelity-plan.md#gui-06aの受入手順) · [拡張エディターのケース](original-gui-fidelity-plan.md#専用エディターと統合の比較順) |
| 6 | **R6／GUI-06DのScript Designer・Message Window・Help** | Scriptの3ペイン、Refresh、ルーチン・変数編集、手動とScript Trackの診断、エラー修正と別起動の再演奏を照合済み。[Script Designerの検証](../development/reconstruction-gui-script-designer-2026-11-12.md) · Helpの独立窓と、Sourceの未保存の入力・選択への復帰を照合済み。[Helpの検証](../development/reconstruction-gui-help-2026-11-12.md)[Containerの検証](../development/reconstruction-gui-container-2026-11-12.md) · [ToolGraphの検証](../development/reconstruction-gui-toolgraph-2026-11-12.md) · [ScriptとHelpの受入](original-gui-fidelity-plan.md#gui-06cと06dの受入手順) |
| 7 | **R6／S5とS6の統合（照合済み）** | S5では同じProjectの外部参照、埋め込み、PChannel処理、Send、Buffer別収録と通知を照合した。S6では欠落、対応外Tool、エラー、取消しと保存失敗からの再試行を確認し、別起動後の2本のWAVはS5と各96,000 framesのPCMが一致した。[S5の検証](../development/reconstruction-gui-s5-2026-11-12.md) · [S6の検証](../development/reconstruction-gui-s6-2026-11-12.md)[S5・S6の操作と受入](original-gui-fidelity-plan.md#s5とs6を同じprojectで通す) |
| 8 | **R3／GUI-04C メーターと演奏設定（照合済み）** | Synth Statusの診断とReset、Output StatusのMute／Solo・改名を照合した。メトロノームとMIDI/Performance Optionsは6/8のカウントと発音・録音開始、機器・AudioPath・発音上限の取消しと別起動を照合した。[Synth Statusの検証](../development/reconstruction-gui-synth-status-2026-11-12.md) · [Output Statusの検証](../development/reconstruction-gui-output-status-2026-11-12.md) · [Transport Optionsの検証](../development/reconstruction-gui-transport-options-2026-11-12.md) |
| 9 | **R3／GUI-04D SecondaryとBookmarks（照合済み）** | 空の4枠、枠別の確定・取消し、準備時間、Bookmarkの別起動・再演奏・欠落時の再選択を照合した。Controlling Segmentと3種類のCut Offで、テンポ切替・個別停止後の復帰、Primaryと別枠の保持音、元文書とBookmarkの保存値を確認した。[Controlling SegmentとCut Offの検証](../development/reconstruction-gui-manual-control-2026-11-12.md) · [Bookmarksと準備時間の検証](../development/reconstruction-gui-bookmarks-2026-11-12.md) · [枠別設定とBookmarksの受入](original-gui-fidelity-plan.md#補助表示と試聴設定の受入) |
| 10 | **R4／GUI-05C DLS Conditions（受入済み）** | 原版撮影を基準に試聴先の選択と編集の入口を追加した。Releaseで同じ鍵の330 Hzと550 Hz、偽と未知条件の無音、取消し、別起動と無変更保存を照合した。[DLS試聴条件の検証](../development/reconstruction-gui-dls-conditions-2026-11-12.md) |
| 11 | **R7-01／GUI-07A 統合候補（照合済み）** | S1〜S3の結果を引き継ぎ、修正候補でS4の最小画面・再生成・別起動・Motifの個別停止を確認した。S2〜S4の範囲WAVは修正前と一致した。同じ候補でS5の外部・埋め込み参照、別起動、Buffer別WAVと個別停止を確認した。S6では欠落・不正RIFF・取消し、保存失敗後の再試行、別起動とS5のPCMとの一致を同じ候補で照合した。[S1](../development/reconstruction-r7-gui-2026-11-12.md) · [S2](../development/reconstruction-r7-s2-2026-11-12.md) · [S3](../development/reconstruction-r7-s3-2026-11-12.md) · [S4](../development/reconstruction-r7-s4-2026-11-12.md) · [S5](../development/reconstruction-r7-s5-2026-11-12.md) · [S6](../development/reconstruction-r7-s6-2026-11-12.md) |
| 12 | **R7-02／GUI-07B 原版との差の修正（GUI照合済み）** | 通常・Synth追加・全表示でツールバーの密度と固定高のロールを照合した。900 ptのSecondary、子窓の閉鎖後の再生対象、設定の別起動復元を確認した。Timelineの拍線・選択・CC、6/8・3分割と横スクロール後の入力、保存とWAV／SMFを照合した。PropertiesとTransportを2文書で照合し、入力欄の選択色を修正した。Band子窓では狭い表示と両入口からの復帰、Pan／Volumeの保存とRoomの再演奏を確認した。[Band子窓の検証](../development/reconstruction-r7-band-2026-11-12.md)。[Timelineの検証](../development/reconstruction-r7-timeline-2026-11-12.md) · [PropertiesとTransportの検証](../development/reconstruction-r7-properties-2026-11-12.md)。[本体と子窓の検証](../development/reconstruction-r7-frame-2026-11-12.md)。[原版画像に対応する作業と受入](original-gui-fidelity-plan.md#優先して詰める差) |
| 13 | **R7-03／GUI-07C 配布候補の確認（照合済み）** | 固定JUCEから構成したarm64 ReleaseをZIPにまとめ、展開して起動・新規作成・保存・別起動・再演奏とS1〜S6の範囲WAVを照合した。同じアプリでS2の折り返し・小節境界停止と演奏WAV／SMF、S5の直接経路とSendの収録、S6の保存失敗と再試行、別起動後のエラーと再演奏を照合した。[配布候補と対応表](../development/reconstruction-r7-distribution-2026-11-12.md) · [展開後のS5・S6の再試験](../development/reconstruction-r7-final-s56-2026-11-12.md) · [最終Releaseの照合順](original-gui-fidelity-plan.md#最終releaseの照合順) |

R6-02のBus編集を追加したR7候補は、固定JUCEから新規構成したZIPを展開し、保存・別起動と左右のPCM、S5・S6とSend・残響の範囲WAVを照合した。[更新候補の配布物と結果](../development/reconstruction-r7-audiopath-buses-2026-11-12.md)

R4-02の条件付きDLSは、通常再生と範囲WAVに条件評価を接続した。更新した配布候補で48 kHzのTransportと48／44.1 kHzの書き出しを比較し、S3のWave区間とS4〜S6の範囲WAVを再照合した。[条件付きDLSの配布候補と受入](../development/reconstruction-r7-dls-transport-2026-11-12.md)

R6-01のMute Trackは上位PChannelへのRemapを演奏に接続した。原版調査と同じ第2小節第2拍でPChannel 3→6を設定し、更新した配布候補で保存・別起動、宛先のDLS、保持音のNote OffをWAV／SMFで照合した。[Remapを含む配布候補と受入](../development/reconstruction-r7-mute-remap-2026-11-12.md)

R0-04の実音の録音・聴取や、R3の物理MIDI機器での確認は、対応する環境で並行して行う。必要な機器や原版の作業データが手元にない試験は結果に残し、独立した実装とMacで可能な試験を続ける。

### 段階別の実装記録

R5ではピアノロールによるPattern編集・共有Partの独立化、Variation／Groove、ChordとChordMapの鍵盤編集、Band変更、StylePlayerの生成とMotifの個別停止、保存・別プロセスでの再生成と再演奏を同じProjectで確認した。[Pattern編集の記録](../development/reconstruction-r5-pattern-roll-2026-11-11.md)・[Chord鍵盤とS4の受入記録](../development/reconstruction-r5-chord-keyboard-2026-11-11.md)

R6-01ではGrooveストリップで作成したCommandをStylePlayerで生成・再演奏し、Groove／Fillの切替を確認した。MarkerとLyricの編集を接続し、Play MarkerからEnterへの切替、物理時刻での歌詞表示、保存・別プロセス再演奏を確認した。Mute Trackは拍単位の消音とPChannel再割当を保存・再読込し、Core Audio callbackとWAVを照合した。Param TrackのカーブとVelocity Toolを接続し、ベロシティによるDLS Regionの切替を確認した。SegmentRefのSecondary Segment／MotifをTimelineで編集し、入れ子の発音・保存・別プロセス復元・WAVを確認した。Primaryでは切替サンプルで元の演奏を終了し、参照先のStart・テンポ・拍子と通知に切り替えた。Control SecondaryのTempo Trackを演奏中のPrimary・Secondaryに適用し、終了後のテンポ復帰と範囲WAVを確認した。共有Muteを親子と手動Secondaryへ適用し、親のMuteへの復帰、再割当のNote Off、Core Audio／仮想Core MIDI／WAVを照合した。共有ChordをMotifの発音時に適用し、SubChord Level、Silent Chord、保持音、制御終了後の復帰とWAVを照合した。ネイティブのStyle Trackを配置し、Pattern境界で共有Commandを適用する。FillとGrooveの切替、制御終了後の復帰、別プロセス再演奏とWAVを照合した。共有拍子を演奏位置・メトロノーム・境界停止・起動に接続した。専用の拍子がないSegmentRefのGrid／Beat／BarとTrack Groupsの違いをReleaseの再演奏・WAVで照合した。残る起動条件へ進む。[Command Trackの実装記録](../development/reconstruction-r6-command-2026-11-11.md)・[MarkerとLyricの実装記録](../development/reconstruction-r6-cues-2026-11-11.md)・[Mute Trackの実装記録](../development/reconstruction-r6-mute-2026-11-11.md)・[Param Trackの実装記録](../development/reconstruction-r6-param-2026-11-11.md)・[SegmentRefの実装記録](../development/reconstruction-r6-segment-ref-2026-11-11.md)・[Primary切替の実装記録](../development/reconstruction-r6-primary-ref-2026-11-11.md)・[共有テンポの実装記録](../development/reconstruction-r6-control-ref-2026-11-11.md)・[共有Muteの実装記録](../development/reconstruction-r6-shared-mute-2026-11-11.md)・[共有Chordの実装記録](../development/reconstruction-r6-shared-chord-2026-11-11.md)・[Style Trackと共有Commandの実装記録](../development/reconstruction-r6-shared-command-2026-11-11.md)・[共有拍子の実装記録](../development/reconstruction-r6-shared-meter-2026-11-11.md)

R6-02ではStandalone／Segment埋め込みのAudioPathを編集し、PChannelルート、音量・パン、Mix-in、Send、効果順を保存した。Waves ReverbとEnvironmental Reverbを内部DSPに対応付けた。Releaseで再読込・発音中Stop・自然残響を確認し、全区間と範囲WAVを独立計算で照合した。GUI-06Bでは保存したFileOutput位置から2本のWAVを収録し、自然終了と再演奏を挟んだ分離、連番、ミックスとの違いを照合した。Windows固有の詳細効果状態と効果のParameter Controlは残る。[FileOutputの検証](../development/reconstruction-gui-file-output-2026-11-12.md) · [AudioPathの実装記録](../development/reconstruction-r6-audiopath-2026-11-11.md)

R6-03ではContainerの参照・埋め込み・aliasを編集し、aliasからSegmentを試聴できる。ToolGraphでは組み込みVelocity ToolのPChannel・ゲイン・順序を編集し、SegmentとAudioPathのステージで適用する。Releaseで文書の保存・別プロセス復元・alias試聴を確認し、順序の変更によるDLS Regionの切替をCore Audio callbackとWAVで照合した。R6-04のScriptと組み合わせてS5へ進む。[ContainerとToolGraphの実装記録](../development/reconstruction-r6-container-toolgraph-2026-11-11.md)

R6-04ではScriptのSource編集と保存、初期化、ルーチン、変数、Trace、aliasのLoad／Play／Stopを接続した。ReleaseでPrimaryとSecondaryの独立停止、欠落・非対応時の行番号、別プロセス復元を確認した。S5のContainer→Script→ToolGraph／AudioPath Send→Lyric通知を同じProjectで照合し、Core Audio callbackとWAVを確認した。[ScriptとS5の実装記録](../development/reconstruction-r6-script-2026-11-11.md)

Script Trackのルーチン、物理・論理時刻、Prepare／Queue／At TimeをTimelineで編集し、Projectに保存した。初回と別プロセスでの再読込後に、各11イベントの検出サンプル、ループ中の変数、エラー後の継続、Secondaryの発音と独立停止を確認した。対応するPlay／StopをWAV書き出しに接続し、共有テンポ、Secondaryの個別停止と入れ子の起動、Primary切替、選択範囲と取消しを検証した。Release GUIで全区間と途中区間を書き出し、DLS波形から独立計算した出力と照合した。展開した配布候補でFarm相当の背景切替、Birdの重ね再生、一括停止を照合した。音響録音・聴取はR0-04と合わせて残る。[Farmの試聴経路](../development/reconstruction-r7-farm-2026-11-12.md)。[Script Trackの実装記録](../development/reconstruction-r6-script-track-2026-11-11.md)

R4ではWave Trackの複数選択、Variationの手動・自動選択とPartロックを実装し、Core AudioとWAVを照合した。Waveイベントの音量・ピッチ幅をネイティブ形式で編集・保存し、同じ再生でのループ・Variation切替とWAV、別プロセスでの再演奏を照合した。Wave TrackのPattern同期をStyle TrackとStylePlayerの生成時の選択に接続し、Release GUIで保存・別プロセス再演奏、Core Audio callback、WAVを照合した。Waveのループ継続と無効化フラグを実装し、Primary切替をまたぐ継続、明示Stop、保存・別プロセス再演奏とWAVを照合した。Wave文書と配置のストリーミングを実装した。12秒のWaveをRelease GUIで編集・保存・別プロセス復元し、Core Audio callbackの欠落0件、範囲書き出しとPCMを照合した。[Waveストリーミングの記録](../development/reconstruction-r4-wave-streaming-2026-11-11.md)・[Wave継続の記録](../development/reconstruction-r4-wave-invalidation-2026-11-11.md)・[Wave範囲の実装記録](../development/reconstruction-r4-wave-ranges-2026-11-11.md)・[Wave自動選択の記録](../development/reconstruction-r4-wave-auto-variations-2026-11-11.md)・[WaveとPatternの同期記録](../development/reconstruction-r4-wave-pattern-sync-2026-11-11.md)

R2／R3／R6ではSegmentのBoundary設定を編集・保存し、Secondary／Transition／SegmentRefのDefault起動に接続した。SegmentRefのSegment Endはループ後の自然終了まで待機する。ReleaseでPlay Markerの優先、別プロセス復元、Core Audio callbackとWAVを照合した。Align／Valid Startを接続し、Enter Markerでの途中開始、Aligned Secondaryのテンポ追従、保存・復元、Core Audio callbackとWAVを照合した。手動Primary QueueをReleaseの演奏MIDIと照合した。文書のPrimary QueueとDefaultの保存・再読込・再演奏を確認した。Invalidationの3モードを照合した。手動枠の共有時計はReleaseのWAV・SMFと範囲書き出しで確認した。[共有時計の実装記録](../development/reconstruction-gui-shared-clock-2026-11-12.md)[Invalidationの実装記録](../development/reconstruction-gui-invalidation-2026-11-12.md) · [手動Primary Queueの実装記録](../development/reconstruction-gui-primary-queue-2026-11-12.md) · [Boundary設定と再生の記録](../development/reconstruction-segment-boundary-2026-11-11.md)・[AlignとValid Startの記録](../development/reconstruction-segment-align-2026-11-11.md)

R3のGUI-04C・Dの補助表示と追加境界はReleaseで照合した。MIDI実機とR0-04の音響録音・聴取が残る。R7ではS3の配置時刻・参照・再演奏を候補で再照合した。[SecondaryとTransitionの実装記録](../development/reconstruction-r3-secondary-transition-2026-11-11.md) · [R7のS3](../development/reconstruction-r7-s3-2026-11-12.md)

初版の計画書作成後に、JUCEの導入とmacOS版の実装を開始した。原版の実行・撮影はWindows側の調査記録を参照する。今回の計画調整では、リポジトリに収録された画像と記録を現行Mac版のソース・既存の検証記録に照らした。

R7到達後は、[後続の近代化計画](macos-development-plan.md)を実装済みの基盤に合わせて改訂する。JSONの新形式、現代的なworkspace、追加のDAW機能等は、近似版の文書・操作を壊さず段階的に加える。R工程で成立した起動、編集、保存、再生を、M0から作り直すことはしない。
