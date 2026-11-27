# Rust版プロトタイプ作成とCPAL検証の計画

2026-11-26 策定。macOS arm64で、RustのGUIと既存C++の編集・再生・保存を一つの操作でつなぐ。そのうえで、同じ再生処理をJUCEとCPALの音声出力で駆動し、音声I/Oを差し替えたときの影響を測る。プロトタイプを次の共通画面の実装へ進められるか、CPALを実用の出力経路として組み込めるかをそれぞれ判定する。[採用した技術基盤](../notes/rust-technology-foundation-2026-11-26.md) · [再構築の進め方](../notes/rust-prototype-and-reconstruction-plan-2026-11-26.md)

## 1. 対象と比較基準

| 用途 | 対象 | 確認すること |
| --- | --- | --- |
| 現行Mac版の基準 | WGUI-17-01のarm64 Release | 実行ファイルと入力のSHA-256、試験用設定、OSと出力機器を記録し、同じ操作を実行する。 |
| 最初の通し試験 | `EditPosition` を含むProjectの作業コピー | 1音の移動、Undo／Redo、再生・停止、保存、別プロセスの再読込。過去の受入とは編集操作が異なるため、今回と同じ操作を現行Mac版で行って比較値を採る。 |
| 再生と描画の負荷 | `Transport Study.pro` の `Stage` | DLS・Wave・CCを含む区間を再生し、スクロール・ズーム時の描画時間、音声コールバック、演奏MIDIと範囲WAVを比較する。 |
| 機器の切替と異常系 | 利用できるCore Audio出力機器と仮想Core MIDIポート | 開始、停止、再開、出力切替、切断と復帰、開けない機器や設定からの再試行を確認する。 |

保管済みのWGUI-17-01候補と入力を作業領域に複製する。Projectは依存素材の相対配置を保ち、設定と出力先を試験用に分ける。新規ビルドと作業データは外部ディスクの開発手順に従う。保管済み入力を使えない場合は、手元の現行Releaseと由来を記録した入力で独立して進められる試験を進め、同一入力での再比較が必要な項目を残す。[統合受入](../development/wgui-17-01-2026-11-21.md) · [保管候補の再試験手順](../../local/evidence/wgui-9ceedcdd/WGUI-17-01/replay.md) · [外部ディスクの開発手順](../development/external-storage.md)

2026-11-26の範囲変更。機材を用意できないため、ユーザーの指示により、外付け音声機器の物理的な抜き差しと復帰、物理MIDIの送受信・時刻・再接続を今回の試験対象から外した。Core Audio出力先の切替、集約装置の消失・復元、仮想Core MIDI、内蔵スピーカーの録音・聴取を受入に用いる。[対象外の検証](../development/rust-prototype-cpal-2026-11-26.md#今回の判定対象外)

## 2. プロトタイプの実装順

1. **現行アプリと別の起動ターゲットを作る。** CargoとルートCMakeを使い、固定JUCEと既存の文書・形式・エンジンを試作へリンクする。現在 `PRODUCER_BUILD_DESKTOP` に連動している固定JUCEのCMakeへの組み込みと音声機器／MIDIのビルド条件を調整し、Rust版が既存の音声経路を使えるようにする。既存アプリのビルドと関連CTestも確認する。[ルートCMake](../../CMakeLists.txt) · [エンジンのビルド条件](../../modules/engine/CMakeLists.txt)
2. **小さなTimelineと名前欄を作る。** `winit`、`Taffy`、`vello_gpu`＋`wgpu`で、ルーラー、Sequenceの1レーン、名前欄、再生・停止ボタンを表示する。Timelineの描画とクリック・ドラッグは同じ座標変換を使う。GPU初期化・表示に問題がある場合は `tiny-skia`＋`softbuffer`へ切り替えられるようにし、CPU経路は明示的に選んでも試す。
3. **日本語入力とフォーカスを確認する。** 名前欄で候補表示、確定、取消し、選択範囲の置換を試す。キャレットに候補位置が追従し、変換中のEnter・Space・EscがダイアログやTransportに伝わらないことを確認する。名前欄と再生・停止ボタンは、キーボード操作とAccessKit経由の名前・役割・フォーカスも確認する。[winitのIMEイベント](https://docs.rs/winit/latest/winit/event/enum.Ime.html)
4. **通常の起動から編集・再生・保存まで通す。** C ABIで既存の文書セッションと再生エンジンを呼び、`EditPosition` を開く。スクロール・ズーム後に1音をドラッグし、移動位置、音高、長さを確認する。Undo／Redo、再生・停止、保存後に終了し、別プロセスで同じProjectを開く。文書と編集履歴は既存セッションで管理し、Rust側は表示状態と操作を担当する。[文書のSession API](../../modules/project/include/producer/project/session.h)
5. **描画方式を比較する。** 同じRust版とJUCE出力で、GPUとCPUを一つずつ使い、Retinaの1280／900 ptで同じ区間と操作を試す。CPU経路の確認にはGPU初期化失敗時の切り替えと、CPU経路を明示選択した実行を区別して記録する。

## 3. CPALの実装と検証

### 3.1 既存エンジンとデバイスの境界

現行の `AudioPlayer` から、機器の準備、オーディオブロックの生成、停止時の片付けをJUCEとCPALの両方から呼べるようにする。再生エンジン、Core MIDI、オフライン書き出しは既存実装を共用する。出力ストリームはJUCEとCPALを選択式にし、試行ごとに片方を起動する。[AudioPlayerの準備とコールバック](../../modules/engine/src/audio_player.cpp#L154)

再生や書き出しの状態変更には現行のJUCEコールバックロックに依存する箇所がある。CPALのコールバックからも整合性を保てるよう、再生状態の更新、録音先や音源の差し替え、停止後の解放を共通の境界で扱う。バッファは事前に確保し、CPALのインターリーブ出力と既存のチャンネル別バッファの変換を境界に置く。コールバックには実際のフレーム数を渡し、機器の再初期化やエラー表示は制御側で扱う。停止後はコールバックから参照される処理とバッファの寿命を確認してから解放する。[現行の状態変更とコールバックロック](../../modules/engine/src/audio_player.cpp#L382) · [CPALのデバイスとコールバック](https://docs.rs/cpal/latest/cpal/)

### 3.2 出力、MIDI、機器変更

1. **Core Audio出力を開く。** 対応構成を列挙し、選択した機器、実際のサンプルレート、チャンネル数、サンプル形式、コールバックのブロック長を記録する。比較は既存の `Stage` の条件である48 kHz／256 framesを第一候補とし、実機で共通に使える設定を選ぶ。要求値と実測値を区別し、条件が異なる結果は別の試行として残す。[CPALの機器構成API](https://docs.rs/cpal/latest/cpal/traits/trait.DeviceTrait.html)
2. **音声フレームとMIDI時刻を合わせる。** CPALが返すコールバック時刻と再生予定時刻を使い、JUCE側のMIDI時刻とエンジンのフレーム位置を対応づける。macOSでは採用したCPAL 0.18.2の見積りにCore Audioの出力ストリーム遅延を加える。時刻源の起点と出力レイテンシーの扱いを記録し、同じ仮想MIDI入力でNote On／OffとCCの順序・位置をJUCE出力と比較する。Stopと機器変更の後は、保持音の終了と時刻の対応が再確立されることを確認する。[CPALの出力タイムスタンプ](https://docs.rs/cpal/0.18.2/cpal/struct.OutputStreamTimestamp.html) · [現行のMIDI時刻変換](../../modules/engine/src/midi_devices.cpp#L349) · [出力時刻の照合](../development/rust-prototype-cpal-2026-11-26.md#音声と仮想midiの送出時刻の照合)
3. **停止、再開、機器切替を試す。** 再生中のStop、再演奏、自然終了、利用できる別の機器への切替を試す。着脱可能な機器があれば切断・再接続も確認する。出力を開けない場合は状態と理由を表示し、再選択で復旧できることを確かめる。JUCEへの切り戻しは同じ試験入力で確認する。
4. **音声入力は独立して確認する。** 現行の再生経路は出力を使用するため、CPAL移行の比較は出力を中心に行う。利用可能な入力機器で、CPALの列挙・開始・受信・停止、権限拒否時の挙動を別に確認する。入力の受信結果と、Projectに音声を録音する機能の検証は分けて記録する。[現行のデバイス初期化](../../modules/engine/src/audio_player.cpp#L48)

VST3／AUホストの確認には既存の処理を再利用し、画面なしの経路には固定JUCEのヘッドレスモジュールを使う。利用できる既知のプラグインで、Rustのイベントループからの非同期ロード、発音、状態復元を確認する。ベンダー独自の編集画面は後続の試作で扱う。[固定JUCEのヘッドレスモジュール](../../third_party/JUCE/modules/juce_audio_processors_headless/juce_audio_processors_headless.h#L43)

## 4. 比較条件と判定

| 構成 | 描画 | 音声出力 | 比較する目的 |
| --- | --- | --- | --- |
| 現行Mac版のRelease | 現行GUI | JUCE | 画面操作、保存値、再生、WAV／SMFの基準 |
| Rust版 | GPU | JUCE | GUI移行後の操作と再生を基準版に照合 |
| Rust版 | CPU | JUCE | GPUとの描画時間差、再生への影響、代替経路の操作を確認 |
| 同じRust版 | GPU | CPAL | 描画条件を固定して音声I/Oの差を確認 |

- **文書と演奏**。同じ入力と編集で、変更したノートの位置・値、Undo／Redo、保存後の復元、開始・停止位置を照合する。`Stage` は同じ範囲・出力設定でオフラインWAVのフレーム数とPCMを比較し、演奏SMFはNote On／OffとCCの時刻・値・順序を比較する。ファイル全体に差がある場合は、メタデータと演奏データを確認して差の原因を記録する。
- **処理負荷**。同じ機器・音声設定・表示倍率・窓幅・入力で、停止中、通常再生中、再生しながらスクロール・ズームの各条件を繰り返す。フレーム時間とコールバック処理時間の分布、処理期限超過、音切れ（ドロップアウト）、監視・収録の欠落、ストリームエラーを記録する。コールバックの計測、書き出し、実音の聴取・録音、仮想MIDIと物理MIDIは個別に判定する。[現行の指標](../../modules/engine/include/producer/engine/audio_player.h#L19) · [現行の検証範囲](../development/building.md)
- **次へ進む判断**。プロトタイプは、描画切替とIME、編集から別起動での復元までが成立し、残る差を修正箇所ごとに説明できれば、複数文書を扱う大枠へ進む。CPALは、同一条件で再生・停止・再開とMIDIが成立し、機器変更後も復旧でき、JUCEと比べて音切れや処理期限超過の再現性のある悪化がないことを目安とする。CPALに追加検証が残る場合は、JUCE出力で進められるGUI作業を続ける。

## 5. 実施記録と引継ぎ

プロトタイプとCPALの結果を `docs/development/` に記録し、ソースと依存の版、構成・ビルド・起動、候補アプリのハッシュ、入力と機器設定、操作、出力・測定ログの参照先を対応づける。検証ごとに確認できた範囲と、素材・機器などの条件が揃ったときの追試を残す。大枠へ進む判断は、本計画と[再構築の進め方](../notes/rust-prototype-and-reconstruction-plan-2026-11-26.md)に反映する。現行Mac版で判断がつかない原版の操作差は、既存資料とCrossOverを参照し、必要なケースをUTMで確認する。

## 6. 進捗

- 2026-11-26。Rust版のReleaseで、EditPositionのGUI編集・Undo／Redo・再生・停止・保存・別起動を通した。Retinaの900／1280 ptでGPU・CPUの4構成を試し、スクロールとズーム後に移動したノートの保存物は現行Releaseと一致した。GPU初期化失敗時のCPU切り替え、アクセシビリティAPIからのボタン名・役割とフォーカスも確認した。[画面と保存の照合](../development/rust-prototype-cpal-2026-11-26.md#editpositionの現行releaseとの直接照合)
- 同日。StageをJUCE／CPALで自然終了まで再生し、仮想Core MIDIの送受信、演奏SMF、範囲WAVを照合した。CPALの出力装置の選び直しと、試験用のCore Audio集約装置の削除・復元後の再生を確認した。ヘッドレスAUとHALion Sonic VST3は、Rustのイベントループからのロード・状態復元・発音を確認した。[音声と機器の検証](../development/rust-prototype-cpal-2026-11-26.md#ストリームの切断再接続とプラグインの追試)
- 同日。Stageで停止・再開を含め、停止中・通常再生中・描画操作中を900／1280 pt、48 kHzの256／512 framesで各構成2回比較した。両ブロック長で自然終了までのコールバックPCMも照合した。[描画計測とPCMの結果](../development/rust-prototype-cpal-2026-11-26.md#停止再開を含む同一条件の描画計測)
- 同日。256 framesでStageの仮想MIDI時刻を照合し、内蔵出力とEV2785で停止・再開後のNote Onと停止メッセージを確認した。Core MIDIの登録済みUSB機器4台はすべてオフラインだった。[仮想Core MIDIへの出力](../development/rust-prototype-cpal-2026-11-26.md#仮想core-midiへの出力)
- 同日。署名した試験用バンドルでmacOSのマイク許可を選び、CPAL入力の開始・受信・停止を確認した。拒否した試行は理由を表示して終了した。[入力許可の試験](../development/rust-prototype-cpal-2026-11-26.md#日本語入力入力機器プラグイン)
- 同日。GPU・CPUの900／1280 ptでOSの日本語IMEを使い、候補位置、確定・取消し、選択範囲の置換、保存・別起動を照合した。複数文書の大枠へ進行可と判定し、JUCE出力で進める条件を記録した。[日本語IMEの実機照合](../development/rust-prototype-cpal-2026-11-26.md#日本語imeの実機照合) · [複数文書の大枠への判断](../decisions/0005-rust-multi-document-prototype.md)
- 同日。StageのGPU＋JUCEとGPU＋CPALをCore Audioのプロセス出力タップでも比較し、再生・停止・再開と自然終了で、取得したサンプル時刻に欠落がないことを確認した。実音を比較しやすい追加素材を作り、そのPCMを両出力とオフラインWAVで照合した。入力・音量を確認して開始する音響収録手順を記録した。[出力タップと音響試験の準備](../development/rust-prototype-cpal-2026-11-26.md#core-audioの出力信号と音響試験用の素材)
- 同日。GPU版GUIから機器を指定できるようにし、48 kHzの256／512 framesで、再生中のCore Audio集約装置の消失、エラーと再試行の表示、同じ装置を作り直した後の再生・停止をJUCEとCPALで確認した。機器指定を外した既定出力での再生も追試した。[GUIからの機器消失と再試行](../development/rust-prototype-cpal-2026-11-26.md#guiからの出力機器消失と再試行)
- 同日。再生中の音声機器だけを失ったときに、保持音を止める信号が仮想Core MIDI宛先に届くことを、256／512 framesのJUCE・CPALで確認した。出力復旧後の再演奏とStopでもMIDIを照合した。[出力機器が消失したときの仮想MIDI](../development/rust-prototype-cpal-2026-11-26.md#出力機器が消失したときの仮想midi)
- 同日。音声タップと仮想MIDIを同じStageの演奏から取得し、内蔵スピーカーでCPALのMIDIが約14.4 ms早く届く差を確認した。Core Audioの出力ストリーム遅延を加えた後は、JUCEとCPALの差の中央値が256 framesで0.795 ms、512 framesで0.084 msに縮まった。[音声と仮想MIDIの時刻照合](../development/rust-prototype-cpal-2026-11-26.md#音声と仮想midiの送出時刻の照合)
- 同日。内蔵スピーカーとEV2785をJUCE／CPALの各プロセス内で双方向に選び直した。CPALの遅延補正値が機器に応じて690／0 framesに切り替わり、両経路で再演奏・停止と仮想MIDIの保持音終了を確認した。EV2785での音声タップと仮想MIDIの同時計測では、両経路の差の中央値は0.099 msだった。[機器の再選択と遅延補正](../development/rust-prototype-cpal-2026-11-26.md#出力機器の再選択と遅延補正)
- 同日。MIDI時刻補正後の同一候補で、Retinaの900／1280 pt、48 kHz・256／512 framesの3構成を各2回、EV2785の出力で再比較した。JUCE出力ではGPU描画のUI側処理時間が短く、GPU固定のJUCE／CPALではコールバック処理期限超過・欠落が全試行0だった。音響収録スクリプトに全サンプルがゼロの録音を検出する処理を追加した。[補正後の描画と音声出力の比較](../development/rust-prototype-cpal-2026-11-26.md#midi時刻補正後の描画と音声出力の比較) · [実機での再開手順](../development/rust-prototype-cpal-2026-11-26.md#実機での再開手順)
- 同日。署名済みRelease候補でGPUを初期化できない条件を作り、900／1280 ptでCPUへ自動切り替えした。EditPositionの移動・Undo／Redo・再生・停止・保存・別起動を通し、保存したSegmentを現行Mac版Releaseと照合した。同じ保存物はMetalで起動したGUIでも確認した。[CPU代替描画での通し試験](../development/rust-prototype-cpal-2026-11-26.md#署名済み候補でのcpu代替描画と編集の通し試験)
- 同日。遅延補正後の候補で仮想Core MIDI入力を両出力で追試した。既に完了した試験の候補・入力・主要な証拠をCT2000X8に保管し、ハッシュと候補の署名を照合した。判定条件ごとの確認済み項目と実機で残る項目を索引にまとめた。[判定根拠の索引と保管](../development/rust-prototype-cpal-2026-11-26.md#判定根拠の索引と保管)
- 同日。MacBookの内蔵スピーカーを使い、StageのJUCE／CPAL出力を内蔵マイクで録音した。入力フレームの欠落は全6試行で0。音響試験用の4本では意図した停止と再開を照合し、発音区間内の20 ms窓で音切れは検出されなかった。CPALの入力診断でも実信号を受信した。[実音の録音と解析](../development/rust-prototype-cpal-2026-11-26.md#内蔵マイクでの実音比較)
- 同日。ユーザーが両出力の録音を聴取し、意図した停止以外の音切れやクリックは聞こえなかったと報告した。計測と合わせ、検証済みのmacOS arm64環境でCPALを選択式の実用出力として組み込み可と判定した。[実用判定](../development/rust-prototype-cpal-2026-11-26.md#現時点の判定) · [採用判断](../decisions/0005-rust-multi-document-prototype.md#cpalの出力経路)

## 7. 最終判定

2026-11-26（日本時間）。第1節で確定した範囲の実装・検証・判定・記録を完了した。外付け音声機器の物理的な切断・復帰と物理MIDIは対象外・未実施として記録した。[判定根拠の索引](../development/rust-prototype-cpal-2026-11-26.md#判定根拠の索引と保管)

| 判定対象 | 結論と次工程 |
| --- | --- |
| Rust版プロトタイプ | **複数文書の大枠へ進行可**。EditPositionの編集・履歴・保存・別起動、GPU／CPU切替、日本語IMEとフォーカスを照合した。次はJUCE出力で2文書の切替、編集・再生対象、IMEのフォーカスを検証する。[採用判断](../decisions/0005-rust-multi-document-prototype.md) |
| CPAL出力 | **検証済みのmacOS arm64環境で選択式の実用出力として組み込み可**。48 kHz／256・512 framesのStage比較24試行で処理期限超過・コールバック欠落は0。出力先の切替、集約装置の復旧、仮想Core MIDI、WAV・SMFを照合し、内蔵出力の録音・聴取でも音切れやクリックの悪化は確認されなかった。[実施記録と実用判定](../development/rust-prototype-cpal-2026-11-26.md#現時点の判定) |
