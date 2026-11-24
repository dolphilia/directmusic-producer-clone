# macOS版の縦型Segment実験機能 実施計画

2026-11-24（日本時間）。DirectMusicProducerCloneのSegmentウィンドウに、**第1小節を下に置き、時間が下から上へ進む縦型表示**を追加する。縦型の再生表示は、ノートが鍵盤まで落ちて発音する「鍵盤追従」と、赤い再生線が上へ移動する「ページ送り」の2方式を用意する。同じウィンドウのツールバーから横型と縦型を切り替え、同じ文書を編集・再生する。最初に実際のSegmentで配置と両方式を確認し、段階を追って横型にあるトラック、編集操作、Propertiesへの入口を縦型へつなぐ。[継続用プロンプト](macos-vertical-segment-prompt.md) · [進捗表](#進捗表)

## 配置と見た目

| 位置 | 縦型での配置と操作 |
| --- | --- |
| アプリのツールバー | Standard Toolbarに縦型切り替えボタンと、縦型で使う「再生表示」の選択を置く。既存のボタン寸法・押下表示・ツールチップに合わせ、アイコンで方向を示す。押下状態と選択は前面Segmentの表示に従う。Segment以外が前面のときは無効にし、Viewメニューからも同じコマンドを呼べるようにする。ツールバーのドック位置と900 ptでの操作を確認する。 |
| 左端の固定ルーラー | 横型上部のルーラーを縦長にした形で、Music Time・Clock Timeの表示切り替え、位置指定、範囲選択、Start・Loopの手掛かりを置く。小節番号と時刻は横書きのまま、小節線や目盛りに添える。 |
| ルーラー右のトラック列 | 横型の上から下への並びを、縦型では左から右へ写す。添付例のようにTempo、TimeSig、Sequenceが並び、BandやMarkerなども現在のトラック順に入る。Sequenceの各Partは横に独立した列を持ち、そのPartのCCレーン群は隣に置く。Partの重ね表示は将来の追加候補とし、各Partを横に並べた状態で受け入れる。 |
| 上端 | ルーラーと各トラックの選択ボタンは、見出しの上に幅いっぱいの細い帯として置く。帯の下にルーラーの表示切り替え、横書きのトラック名、開閉、Group・PChannel、音色・Band操作を置く。見出しの下からルーラーと時間グリッドが始まる。ヘッダーは縦スクロール中も上端に留まり、トラック側のヘッダーは横スクロール時に対応する列と一緒に動く。 |
| 下端 | Sequence列の下に鍵盤を置き、低音を左、高音を右にする。鍵盤は縦スクロール中も下端に留まり、横スクロールでは対応する列と一緒に動く。 |
| 列幅とスクロール | 列の境界をドラッグして幅を変える。Tempo・TimeSig・Bandは値や短い名前を読めるコンパクトな既定幅、Sequenceは鍵盤と音符を操作できる幅から始める。狭い列では表示を省略し、ツールチップやPropertiesから全文と値を確認できるようにする。幅は縦型の表示設定として文書ごとに保持し、トラック追加・削除後は同じ列と確認できる設定だけを引き継ぐ。右のスクロールバーとタイムズームが時間軸、下の水平スクロールが列の表示範囲を扱う。Partごとの音域移動・音高ズームは各Partの操作として残す。 |

Mac版のクラシックな枠、面取り、トラックヘッダー、鍵盤の白鍵・黒鍵、地色、グリッド、選択色を使用する。横型で見分けられる通常・選択・無効・警告を、縦型でも既存部品と配色で読み取れるようにする。文字とアイコンは読みやすい向きに描く。小節線と拍線の強弱、ノートの開始と長さ、編集カーソルと再生線の区別を保つ。画面の寸法と余白はMac版の既存部品を基準に、1280／900 ptの候補で確かめる。試作のOverviewは、ルーラーとスクロールバーをそろえた後、長いSegmentで離れた小節へ移動するときの補助として評価する。[現行のTimelineの表示・操作](../development/reconstruction-gui-timeline-gestures-2026-11-12.md) · [共通画面とツールバー密度](../development/reconstruction-gui-toolbar-density-2026-11-12.md)

![ユーザー提供の配置スケッチ。左側に縦長ルーラー、Tempo、TimeSig。右側に縦型Sequence。鍵盤とヘッダーは下端。](assets/vertical-segment/layout-sketch.png)

図はユーザー提供の当初の配置案（808 × 981 px）。左ルーラー、横に並ぶ列、下端の鍵盤、右端と下端の操作部を配置の根拠にした。現行版ではルーラーとトラックのヘッダーを上端に置く。HTML試作は時間の向きと譜面の流れの比較に使う。縦型の再生位置と画面の移動は次節に従う。[縦型試作](../../prototypes/vertical-segment/index.html)

## 縦型の再生表示

| 方式 | 再生中の画面 |
| --- | --- |
| **鍵盤追従（既定）** | 発音位置をピアノロールの下端と鍵盤の境界に固定する。ノートの開始側の下端が鍵盤に届く時刻が、そのノートの発音開始に当たる。赤い再生線は表示せず、全列の小節線・イベントが同じ時間軸に沿って下へ流れる。長音は後続部分が続いて下端へ流れ、ロールの下端で順次切り取られる。和音は開始時刻が同じノートの下端が同時に届く。 |
| **ページ送り** | 譜面をページ内に固定し、赤い再生線を下から上へ進める。線が表示範囲の上端に近づいた時点で、後続の時刻が見えるよう全列とルーラーを一度に送り、同じ再生位置の線を次のページの下側へ移す。現行横型の追従処理を参考に、下端から表示範囲の90%を送りの目安とし、送り直後の線は下端から25%を初期値とする。短いSegmentと終端付近では表示範囲に応じて位置を調整する。 [横型のページ送り処理](../../apps/desktop/src/editors/Timeline.cpp#L3255) · [現行Transportの追従](../development/reconstruction-gui-transport-position-2026-11-12.md) |

両方式とも、既存Transportが決める発音時刻と演奏位置に描画を合わせる。鍵盤追従では、描画時に取得した再生tickをロール下端の時刻とする。その時刻の音の開始辺が鍵盤との境界に重なる。ページ送りでは、送りが発生した更新で再生tickを読み直さず、そのtickを新しい表示範囲に投影する。描画更新とCore Audio callbackの照合では、GUIの更新間隔と計測精度も記録する。[採用した時間軸と再生表示](../decisions/0004-vertical-segment-playback.md)

「再生表示」での変更は再生中にも適用し、演奏位置・発音状態・編集カーソルを保持する。最後に選んだ方式はSegmentごとのMac側表示設定に保存する。手動で別の位置を見るときは自動追従を外し、追従に戻すと演奏中のtickに合わせる。保存済みStart・途中再生・カウントイン・ループの折り返し・演奏元の切り替えでは既存Transportの時刻と状態を使う。

| 確認項目 | 通常Releaseでの確認手順 |
| --- | --- |
| 鍵盤追従 | 先頭の単音と和音、ページ境界をまたぐ長音を含むSegmentを再生する。赤い再生線が表示されず、Note Onのtickがロール下端の時刻になること、長音は終端が届くまで鍵盤側から順に切り取られることを画面と演奏収録で照合する。 |
| ページ送り | 同じ素材で赤い線がページ内を下から上へ進むことを確認する。送りの前後でルーラーと全列の表示開始tickが揃うこと、送りを起こした更新の再生tickで線が新しいページの下側に描かれることを採取する。 |
| 再生中の切り替え | 長音の途中で両方式を切り替え、横型にも切り替える。演奏の識別子と編集カーソルが変わらず、保持音が予定のNote Offまで続くことを確認する。同じ開始位置・ループ条件の横型と演奏SMFを照合する。 |

## 文書・座標・再生の接続

- **同じSegmentウィンドウと編集状態。** アクティブな `Timeline` が文書、編集カーソル、対象トラック・Part、選択とPropertiesを引き続き扱う。縦型の描画・ポインター操作・列配置は `apps/desktop/src/editors/` のJUCEコンポーネントに置く。切り替えには同じ文書とコマンドを使い、前後でUndo／Redo、未保存状態、Propertiesの対象を引き継ぐ。両表示のスクロール・ズーム・音域は個別に保持し、切り替え直後は選択や編集位置を見つけられるよう必要な範囲を表示する。 [Timelineの公開APIと表示状態](../../apps/desktop/src/editors/Timeline.h) · [文書とPropertiesの接続](../../apps/desktop/src/Main.cpp#L5805)
- **全列で共通の時間座標。** 縦型では、表示基準のtickから離れるほど後の時刻を上に描く。同じtickの水平線をルーラーと全列で共有し、小節・拍・Gridの境界は各列が参照する拍子マップから求める。拍子が異なるGroupでは小節線が異なっても、同じtickは同じ高さになる。既存のMusic／Clock Time間の変換を使い、描画・クリック・ドラッグ・範囲選択は同じ変換と丸め境界を参照する。ノートの物理時刻・論理時刻・所属拍・オフセットの扱いは既存の編集処理に合わせる。列の幅や横位置は独立した表示量とする。 [拍子区間とGroupの比較基準](macos-windows-gui-followup-9ceedcdd-plan.md#wgui-10-timelineの表示と時間変換)
- **既存Transportと編集コマンド。** `Main` が演奏元と状態を判定し、`Timeline::setPlayhead` に渡すtickを、方式ごとの表示位置の計算に使う。再生開始位置、発音、停止、ループの処理は既存の再生経路で扱う。編集は既存の挿入・変更・削除・Clipboard・`Document::apply` を使い、選択通知をPropertiesに届ける。鍵盤試聴はPartのPChannel、Track Group、対象時刻を既存経路へ渡す。 [再生位置の配信](../../apps/desktop/src/Main.cpp#L12147) · [ノート変更](../../apps/desktop/src/editors/Timeline.cpp#L10703) · [文書と履歴](../../modules/project/include/producer/project/document.h#L44)
- **表示設定とファイル互換。** 初めて開くSegmentは横型で表示する。縦型の選択と列幅などを復元する段階では、既存のMac側表示設定に任意項目として追加し、従来の設定と保存済みSegmentも開けるようにする。切り替え、ズーム、表示先の移動、列幅の変更では文書の内容、ファイルのdirty状態、編集履歴を保持する。

## 現行機能の引継ぎ

各段階で、着手時の横型Releaseが提供する操作を採取する。表を出発点に列・ルーラー・ヘッダー・ショートカット・コンテキストメニュー・外部エディターへの入口まで棚卸しし、実施記録に縦型での対応と確認結果を付ける。開発途中に横型から使える操作も、縦型への接続状況を進捗に残す。専用の子ウィンドウがある機能は、縦型の対応する列から現在の子ウィンドウを開き、選択や編集結果を戻せれば共通の導線として受け入れる。

| 現行の要素 | 縦型で引き継ぐ内容 | 担当 |
| --- | --- | --- |
| Segmentとルーラー | Music Time・Clock Time、拍線と小節線、先頭・開始・終端・ループ、範囲選択、タイムズーム、スクロール、Properties、鍵盤追従・ページ送りと手動移動 | VSEG-01・02 |
| トラックヘッダーと列 | トラック追加・削除、既存順序、選択・複数選択、Group・Flags、折りたたみ、列幅、PChannel・音色／Bandの入口。未知トラックは横型と同じ情報と操作範囲を引き継ぐ | VSEG-02・04 |
| Sequence PartとCC | 複数Partの横並び、鍵盤・打楽器名・試聴、Snap、ノート・範囲・矩形選択、開始と終点の伸縮、Velocity、Clipboard・Quantize・Undo。CCの複数レーン、値と端点、曲線、Reset、Propertiesと演奏への反映 | VSEG-03・04 |
| Tempo・TimeSig・Band | 既存の値・参照・文脈ラベル、同時刻の選択、挿入・編集、Group別の拍子、Band Editor・音色割り当て、先行ラベルが対象端に残る挙動 | VSEG-02・04 |
| Chord・ChordMap・SignPost・Command／Groove・Style・Pattern | イベントと参照、選択・編集、Compose Chords、埋め込みPatternとVariationの子エディターへの入口、Style・Bandの関連操作 | VSEG-05 |
| Marker・Lyric・Mute・Parameter Control・Segment Trigger・Script | 同時刻・同拍の項目、レーンの区別、範囲選択・Clipboard、曲線、参照編集と警告、外部ドロップ、実行結果。現行のセル内で複数の役割を持つ項目は小レーン・記号・Propertiesへ対応づける | VSEG-05・06 |
| Wave | Part・Layer・Variation、波形と参照、Treeからの配置、移動・伸縮・Properties、Music Time／Clock Time、欠落時の復旧と再演奏 | VSEG-07 |
| 共通操作と再生 | フォーカス、ショートカット、Properties、選択文書とPrimary、Secondary・Transition、保存・別起動、対象に応じたSMF・WAVの書き出し | VSEG-01〜08 |

トラック名・表示・編集の確認には現行の機能一覧と、拍子・フレーズ・入れ子の再生・参照復旧の受入結果を使う。[現行の操作手順](../development/building.md) · [トラックの型](../../modules/formats/include/producer/formats/directmusic.h) · [WGUI-17-01の統合受入](../development/wgui-17-01-2026-11-21.md)

## 実施順と受入条件

### VSEG-00 比較基準と機能の棚卸し

着手時のソース、固定JUCE、ビルド先と起動候補を記録し、1280／900 ptの横型を採取する。WGUIの統合受入と、着手時の現行版に加わった差分を確認する。再生線が右端付近から次の表示範囲の左側へ移るときの時刻と位置も採取する。機能の引継ぎ表に対応する操作入口と結果を列挙し、比較用Projectを決める。基本素材はTempo・TimeSig・Sequence 2 Part・Band・CCとし、第1音・和音・長音・ページ境界をまたぐ発音を照合できるようにする。別の素材でGroupの異なる4/4→6/8、空Part、途中開始とループ、別文書、Waveと外部参照を扱う。既存の再利用可能な入力を優先し、不足する条件を合成する。

受入は、同じ入力・幅・再生条件で横型と縦型を比較でき、採取済みの横型の操作と検証が必要な残件を次の段階から参照できること。

### VSEG-01 ツールバー切り替えと2方式の再生

Standard Toolbarに表示切り替えと再生表示の選択を実装する。実際のSegmentからSequenceを2列まで描き、下の鍵盤、左の小節ルーラー、横書きの上端ヘッダーを置く。鍵盤追従の発音位置を基準にして時間座標を検証し、その座標を使ってページ送りと赤い再生線をつなぐ。既存Transportを使い、再生中の方式切り替えと手動スクロールからの復帰を確認する。

受入は、第1小節が下にあり、鍵盤追従では各ノートの開始辺が鍵盤に届く位置と発音開始が合うこと。ページ送りでは、赤い線が上端付近まで進み、送ったページの下側に同じ再生tickで現れること。1280／900 ptで両方式を比較し、第1音・和音・長音・送りの直前と直後のNote On／Offを照合する。保存済みStart、途中のカーソル再生、有限ループ、停止で既存Transportと表示が一致し、再生中に方式や横型・縦型を切り替えても演奏時刻と発音状態が保たれること。別のSegmentを前面にしたときの操作対象と演奏元、空のSegment、子窓の最大化・復元も確認する。

### VSEG-02 ルーラー、トラック列、幅の調整

既存のトラック順と開閉に従い、全列のヘッダー、幅調整、時間と列の独立スクロールをつなぐ。Music／Clock Timeのルーラー、編集カーソル、範囲選択、タイムズーム、Start・Loopの表示をそろえる。Tempo・TimeSig・Bandは表示を先行し、同時刻を別の列で照合できるようにする。各Partの音域と列幅の設定を読み書きする。

受入は、列幅の変更・横スクロール・縦ズーム後も、ルーラーの線、対象列のセル、ノートの時刻が一致すること。4/4→6/8と異なるGroupの格子が正しく、幅を詰めても主操作と全文確認ができること。両方式でズームや窓の高さを変えても、鍵盤の境界または赤い線に現れる演奏時刻が合うこと。幅・縦型の選択・再生方式が別起動で戻り、旧表示設定から起動でき、表示操作だけでSGPのバイト列とUndoが変化しないこと。

### VSEG-03 Sequenceの編集と鍵盤試聴

選択したPartのノートを入力・移動・上下端で伸縮・削除できるようにする。上ドラッグは時刻を後へ、右ドラッグは音高を上へ移す。既存のProperties、試聴、Snap、矩形選択、Velocity、Quantize、Clipboardへつなぐ。ノート本体・端・鍵盤・幅の境界を区別して捕捉する。プレビューは確定前の表示に使い、Escで戻せるようにする。

受入は、解放でUndo 1回、Escで値と履歴が保持されること。横型・縦型を切り替えても選択の対象トラック・PChannelが明確で、横型で同じ操作をした保存値と比較できること。複数Part、拍子境界、非ゼロのオフセットと所属拍、Snap各方式、別文書へのClipboard、保存・別起動・演奏を照合する。

### VSEG-04 Tempo・TimeSig・BandとCCの編集

Tempo・TimeSig・Bandの縦型列から、値・同時刻の候補・コンテキスト操作・Properties・Band Editorへつなぐ。Tempoの変更と先行値、TimeSigのGroup別境界、Bandの時間位置と試聴先を照合する。CCは親Partの横に配置し、縦軸を時間、横軸を値とする。値域・中央値、複数種類の開閉、曲線の形とResetは既存の意味を保ち、方向のある操作は時刻と値のどちらに作用するかを表示でも明確にする。

受入は、手動スクロールと追従時のラベル、同時刻選択、CCの移動・端点・取消し、PartのPChannelを狙った音色変更が横型と同じ保存・演奏結果になること。代表素材で別起動、CC ResetのあるループとBandの前後を照合する。[スクロール時のトラックラベル](../development/segment-scroll-captions-2026-11-23.md) · [音色とBandボタン](../development/sequence-part-instrument-buttons-2026-11-22.md)

### VSEG-05 和声・StyleとMarker／Lyric／Mute

Chord、ChordMap、SignPost、Command／Groove、Style、埋め込みPatternを順に接続する。Marker・Lyric・Muteの区別と選択、表示文脈、編集の入口をそろえる。

受入は、Chord生成・Style参照・Pattern編集から戻ったときに対象と時刻が合い、保存・別起動後に同じ演奏が得られること。Markerの種類、Lyric、Muteの対象PChannelを狙って編集でき、選択・Clipboard・境界再生の結果を横型と照合できること。

### VSEG-06 Parameter Control・Segment Trigger・Script

Parameter Controlの対象と曲線、Segment Triggerの参照・ドラッグ・範囲、Scriptの配送と参照選択を縦型から使えるようにする。既存の欠落や競合への表示、修復の入口を維持する。

受入は、反転した時間軸でも同拍・同時刻の項目と、選択中の対象・Propertiesが一致すること。保存・別起動後のパラメータ、参照と発火時刻、取消しと復旧を前回の受入素材か同等の合成入力で照合する。

### VSEG-07 Waveの列と配置

WaveのPart・Layerに縦の時間軸を適用し、波形・タイトル・Variation・欠落、Treeからの配置、Part・Layer移動、伸縮とPropertiesへつなぐ。

受入は、WaveのMusic Time／Clock Timeの開始・長さ・Layer・Variation・参照・source offsetを、表示、Properties、保存物で照合できること。別起動後の再演奏・範囲WAVが、同一入力・同一条件の横型と一致すること。

### VSEG-08 通常Releaseの統合受入

同一のRelease候補とProjectで、ツールバー切り替えから、複数列と幅調整、範囲・ノート・CC・Band・Wave・参照の編集、Undo／Redo、保存・終了・別起動・再生まで通す。横型で始めて縦型で確定する操作と、縦型で編集して横型で確認する操作を両方含める。両方式で演奏して停止し、気になる音を直して再演奏する。長音が続いている間に方式を切り替え、同じ演奏位置で保持音が続くことを確認する。同じProject・開始位置・再生条件で横型と縦型2方式の発音の順序と時刻をCore Audio callback・演奏SMFで照合する。Toolbar・フォーカス、複数文書でのPrimary／SecondaryとTransition、ProjectのTree／Propertiesへの回帰を、影響範囲に応じて既存のWGUI・S1〜S6の素材で確認する。

各段階の受入条件を満たし、棚卸しした列と操作の対応、採用した配置、統合受入の証拠を記録した時点で完了とする。意図的に操作を置き換えた場合は、同等の編集結果に到達できる場所を記す。必要な検証が残る項目は確認待ちとし、確認済みの範囲と追試条件を進捗表からたどれるようにする。[横型の統合受入と残差](../development/wgui-17-01-2026-11-21.md)

## ビルド・検証・引継ぎ

- C++20・固定JUCE 9.0.5・ルートCMakeを使う。構成・コンパイル・CTestは同じビルドディレクトリで行う。外部ディスクの既存手順に従い、RTL9210B-CGにこの機能用のビルド先と作業コピーを用意する。ローカルで進める場合は `build/vertical-segment/` と `local/scratch/vertical-segment/` を使う。正式なfixtureは出自・生成条件とともに `tests/fixtures/` で管理する。 [開発環境](../development/building.md) · [外部ディスクの開発手順](../development/external-storage.md)
- 縦型の座標往復、境界の丸め、異なるGroup、低いズームでの重なりなど、縦型で新たに誤りやすい条件は座標変換に絞って自動検証する。通常ReleaseのGUIでは、実際の表示と入力、フォーカス、取消し、保存・再読込を確認する。演奏条件が関わる段階では、同じ素材と設定でCore Audio callbackと必要なSMF／WAVを照合する。構成、コンパイル、CTest、起動、GUI、保存物、callback、音響録音・聴取、物理MIDIは実施範囲をそれぞれ記録する。
- 各段階の結果は `docs/development/macos-vertical-segment-<番号>-<日付>.md` に、入力の由来、使用した候補と実行ファイルのハッシュ、設定、操作、結果、残件を記す。代表画像・保存物・出力・ログを `local/evidence/vertical-segment/<段階ID>/` から参照できるようにし、外部保存では既存の保管手順を使う。採用した判断は `docs/decisions/`、確定した構成は `docs/architecture/` に必要な範囲で反映する。
- 添付図はユーザーの配置案、HTMLは方向と追従の試作、既存Macの実装とWGUI記録は機能と外観の比較基準とする。原版との一致に関する記述は従来の参照基準に従う。この実験の受入はmacOS版で行い、Windowsの追加観測は既存の比較計画に従う。 [参照基準](../reference/directmusic-producer-macos-baseline.md) · [現行WGUI計画](macos-windows-gui-followup-9ceedcdd-plan.md)

## 進捗表

| 段階 | 状態 | 再開時に見るもの |
| --- | --- | --- |
| VSEG-00 | 基準採取済み | 固定JUCEのRelease、CTest 157件、1280／900 ptの横型、比較入力。発音とページ送りの同時比較はVSEG-01へ。[記録](../development/macos-vertical-segment-00-2026-11-24.md) |
| VSEG-01 | 受入済み | 1280／900 ptで両方式の切り替えと演奏SMF一致。保存済みStart、途中開始、カウントイン、手動スクロール、別文書、空のSegmentと子窓を確認。[記録](../development/macos-vertical-segment-01-2026-11-24.md) |
| VSEG-02 | 受入済み | 900 ptで列幅・複数トラックの範囲、46 ptの列からProperties、旧設定復元を確認。1280 ptで拍子変更点のGroup別SnapとClock Timeの秒目盛りを照合。[記録](../development/macos-vertical-segment-02-2026-11-24.md) |
| VSEG-03 | 受入済み | 単音・複数音、Group別の範囲・上下端伸縮、別文書への貼り付けでPChannel・offsetを確認。横型でのUndo／Redoと縦型の別起動・再演奏を照合。[記録](../development/macos-vertical-segment-03-2026-11-24.md) |
| VSEG-04 | 受入済み | Expression、音色とBand Editor、CCの開閉・作図、TempoとTimeSig、有限ループのCC Resetの演奏SMF、Band前後の発音時刻とPCMを照合。[記録](../development/macos-vertical-segment-04-2026-11-24.md) |
| VSEG-05 | 受入済み | 譜面の和声生成と外部Style参照、内蔵Pattern、Lyric・Mute、Markerの範囲・Clipboard・境界再生を確認。内蔵Pattern Variationの演奏SMFは横型と全バイト一致。[記録](../development/macos-vertical-segment-05-2026-11-24.md) |
| VSEG-06 | 受入済み | Velocity、Clocktime Echoの編集と一括操作、Trigger／Scriptの移動・参照設定・別起動、Triggerの発音開始frameとScriptの呼出しtickを照合。複数Echo曲線のドラッグは横型から利用可能。[記録](../development/macos-vertical-segment-06-2026-11-24.md) |
| VSEG-07 | 受入済み | 両時間方式のWave移動と範囲WAV一致、Tree配置、Variation、Layer・Part間移動、時間方式をまたぐ往復と終端伸縮、欠落復旧と別起動後の発音を確認。[記録](../development/macos-vertical-segment-07-2026-11-24.md) |
| VSEG-08 | 統合受入済み | 同じ通常Releaseで1280／900 pt、統合編集・Undo／Redo・別起動、横型と縦型の演奏SMF・範囲WAV一致を確認。独立Secondary、Direct／Bridge、S1〜S6とEchoを照合。[記録](../development/macos-vertical-segment-08-2026-11-24.md) |

再開時は進行中の段階を優先し、その段階で必要な条件と採取済みの証拠を確認する。前提が揃っている作業は続け、依存する箇所には再開条件を記す。[継続用プロンプト](macos-vertical-segment-prompt.md)
