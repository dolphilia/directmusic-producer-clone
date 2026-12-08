# ProducerとHALionの連携を広げるための調査

2026-12-08。Producerの基準は **4421fc95**、macOS 15.8.3 arm64、JUCE 9.0.5。HALion 7とHALion Sonic 7はVST3 **7.5.10.1206**。現行の製品コード、固定JUCE、Steinbergの公開仕様、既存の実機記録、今回の独立ホスト試験を照合した。Producerでは両製品の共有16パート、Band／Sequenceの音色選択、保存とWAV、HALion 7での先読み切替と名前付きエフェクト制御まで実装済み。[共有ラックの設計](../decisions/0011-halion-default-instrument.md) · [利用ガイド](../guides/halion/README.md)

## 候補と優先順

| 順位 | 機能 | 足場と追加の検証 |
| --- | --- | --- |
| 1 | **16パートのミキサーと、パラメーター名で選ぶオートメーション** | 既存のCC、公開パラメーター、曲線編集を活用できる。まずHALion 7の共通操作を画面から選べるようにし、同じ仕組みをSonicへ広げる。 |
| 2 | **別出力をProducerで受けて、パート群とAUXのWAVを同時に作る** | 独立ホストでHALion 7の追加バスから音声を取得できた。Producer側でバス選択・ミックス・収録の接続が必要。 |
| 3 | **音色の試聴、お気に入り、Project内の使用音色と欠落の一括確認** | 既存ブラウザーと保存済みの音色参照を使える。試聴の元状態への復帰と、移行時の候補照合が必要。 |
| 4 | **Sonicの開始待ちと曲中切替を改善** | 事前読み込みと空きSlotで発音した既存試験がある。16パートと両立する条件、保持音、停止、途中再生を再照合する。 |
| 5 | **奏法名での切替と、音符1つずつの演奏表現** | キースイッチ・CCによる奏法切替から着手できる。VST3固有のNote Expressionには音符IDの保持と入力イベントの追加が必要。 |

## ミキサーとオートメーション

Producerの最初の画面にはPChannel、現在のBandの音色、音量、パン、Expression、AUX 1〜4、Mute／Soloをまとめられる。調整の保存先は、停止中に編集するBandの基準値、曲中のSequenceの値、全体に保存するMultiの値に分けて設計する。共有ラックの現在の出力処理は、PChannelの配送状態を観測する一方、共有インスタンスのステレオ出力から個別パートの信号を求めていない。個別の音量メーターには出力分離または音源が提供する別の値が必要。[ラックのMIDI・出力処理](../../apps/desktop/src/playback/PluginRack.cpp) · [実機CCとAUXの対照](halion-mixer-2026-12-07.md)

既存の **HALion Automation…** はPChannelとCC102〜119を入力し、現在の公開名とVST3 IDを保存する。汎用の **PluginParameterEditor** も、パラメーターのグループ、値、編集通知を持つ。初手は、公開パラメーターを検索・選択し、その場で既存のCCレーンを作る画面にできる。次にCC番号を消費しないパラメーター名付きレーンと、HALion側のノブ操作の記録を検討する。VST3はパラメーター変更をサンプルオフセット付きのキューで受け渡せるため、内部曲線ではMIDI CCの128段を越える選択肢がある。途中再生、ループ、範囲WAVで同じ値が復元されることを先に受け入れる。[Producerの名前付き割り当て](../../apps/desktop/src/appearance/PluginInstruments.cpp) · [汎用パラメーター編集](../../apps/desktop/src/appearance/PluginParameterEditor.cpp) · [VST3のパラメーター変更キュー](https://github.com/steinbergmedia/vst3_pluginterfaces/blob/4f547e8e102b47de4a8b8aaf343c73b700786372/vst/ivstparameterchanges.h)

音源側のProgramやMultiを読み込むと公開名が変わる。Sonicでは今回も、起動直後に **Automation 3** と列挙されたID **303169538** が、処理を進めた後のMultiで **Reverb.Mix** として見つかった。独立JUCEホストで表示値を0と100に変更できた。今回使ったNovel Pianoの保存済み状態では、通常の発音レベルでの効果差を再現できなかった。動作する制作環境で保存したSonicのMultiを使い、残響のPCM比較を受入に含める。[以前のSonicのパラメーターとPCM照合](halion-sonic-novel-piano-2026-11-24.md) · [Sonicのオートメーション設定](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/automation/automation_setting_up_c.html)

同じ版のSonicを工場GM Multiにして、VST3の **S1 Volume** を直接0 dBと−120 dBに設定した試験では、ch 1の48 kHz WAVの左ピークは0.133590と0だった。S1を−120 dBにしたまま鳴らしたch 2の対照は左ピーク0.133590。名前で選んだ公開パラメーターで、対象Slotに限って音量が変わることをPCMで確認した。

ProducerではSonicの名前付き割り当てを、設定画面とProjectの保存形式の検証から外している。パラメーター一覧の更新を監視する実装もHALion 7の共有時が対象。Sonicへの展開では3箇所をそろえ、保存済みのIDと名前が一致するまで送信を待つ。複数の同名ノブの候補を出す場合は、Slotやユニット、共有AUXかどうかを表示する。公開名の違うパラメーターへ同じIDで値が届かないことも比較する。[画面の対象製品判定](../../apps/desktop/src/appearance/PluginInstruments.cpp) · [Project検証とパラメーター一覧の更新](../../apps/desktop/src/playback/PluginRack.cpp)

## 追加オーディオ出力とWAV

今回の公開VST3列挙では、HALion 7に**ステレオ32バスと5.1出力1バス**、Sonicに**ステレオ16バス**があった。ProducerのHALion 7ホストは、プラグインが追加出力へ書くため全バッファを用意する。ライブとWAVへ合流させる処理ではメインの2チャンネルを読む。HALionエディターで追加出力へ送った音をProducerで受ける経路はここに加えられる。[現在のバス確保とミックス](../../apps/desktop/src/playback/PluginRack.cpp) · [HALion 7の出力](https://www.steinberg.help/r/halion/7.5/en/halion/topics/installation_setting_up/outputs_selecting_t.html) · [Sonicの出力](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/mixing/hs_routing_c.html)

試験ではローカルの単体シンセをA1とA2にロードした。HALion 7のLuaからA2の **Slot-Bus** を **Out 2** に指定し、VST3バスを有効化した独立SDKホストでA2の音を処理した。メイン出力のピークは0、Out 2のピークは0.251395だった。HALion内部での配線とProducer側のバス受信は別々に設定できる。最初の受入は **Main音楽／ドラムOut 2／必要に応じてAUXリバーブOut 3** といった2〜3系統で、既存メインWAV、分割WAV、合算結果を比較する。[HALion Luaの出力バス指定](https://steinbergmedia.github.io/halion-script-api/HALion-Script/pages/Bus.html)

Multiを保存し、別プロセスでチャンネルごとにノートを入れて48 kHz・24 bitステレオWAVにした。各試行は一方のSlotだけを演奏した。

| 別起動後の入力 | Main WAVの左ピーク | Out 2 WAVの左ピーク |
| --- | ---: | ---: |
| A1 | 0.251395 | 0 |
| A2 | 0 | 0.251395 |

Slotの出力とは別に、Program内のLayer／Zoneが独自出力を持つことがある。共有AUXの残響をどのファイルへ入れるか決める。HALion 7のポートBへ切り替える曲では、同じ論理パートの古いSlotと新しいSlotを同じ出力グループに含め、保持音と残響が分断されないことを確認する。休符中のSlot再利用では、現行の静音判定がメイン出力を見ているため、出力を広げる際は使用中のバスも判定に含める。ProducerのAudioPathにはBuffer別WAVの保存経路があり、ファイル名・同時収録・無音中のフレーム数の扱いを再利用できる。[HALionのSlot出力とLayer／Zone](https://www.steinberg.help/r/halion/7.5/en/halion/topics/managing_sounds/slot_controls_r.html) · [休符中の再利用](halion-silent-slot-reuse-2026-12-07.md) · [Buffer別WAV収録](reconstruction-gui-file-output-2026-11-12.md)

## 音色ブラウザーとProject移行

現行ブラウザーは分類検索、同名の識別、Program／Layer／Multiの区別、ローカル単体ファイルの選択を持つ。最も小さい改善は **使用中の音色／最近使った音色／お気に入り** と、確定前の試聴。試聴は現在のBandを編集せず、現在の演奏と衝突しない試聴先で行う。次に、移行先で工場ライブラリ・ローカルファイル・SonicのGM割り当てを開く前に一覧化し、不足したものを一括で再リンクする。候補が複数のときはライブラリ名や識別子を表示する。ユーザー作成の単体ファイルはProject相対の参照を候補にできる。[現在のブラウザー](../../apps/desktop/src/editors/HalionProgramBrowser_mac.mm) · [MediaBay索引と音色保存](halion-band-program-browser-2026-12-07.md) · [Project移行の現在の手順](../guides/halion/save-export.md)

Sonicでは、今回も **IProgramListData** のリスト0は対応を返したが、選択先を変えて呼んだ **getProgramData(0,0)** は両製品それぞれの試験状態でエラーになり、出力は0バイトだった。既存の単体ファイルを読み込めることは実機確認済み。工場音色一覧と任意プリセットの自動ロードには、MediaBay上のファイルまたは配信元で実際に供給される単体Programと、対象Slotでの発音が必要。GM番号を割り当てたProgramと単体ファイルの登録を改善する方が、現時点で確実。[公式SDKとJUCEの単体音色試験](halion-vst3-sdk-juce-2026-12-07.md#スロットを選んで単体音色を読み込む) · [SonicのGM番号と単体ファイル](../guides/halion/sonic.md)

## Sonicの開始準備と曲中切替

現行のSonicは、番号が変わった開始音色に5秒の準備判定を置く。以前の実機では、目的のProgramをロードしたMultiを復元すると初音から正しい音が鳴り、Program Changeの表示値だけでは準備状態を判別できなかった。開始位置のBand、音色、配線、プラグイン版が一致する準備済み状態の再利用と、準備対象の一覧表示が候補。全音色への一律な短縮は避け、初音のPCMを対照と照合する。[製品の準備判定](../../apps/desktop/src/appearance/PluginInstruments.cpp) · [Sonicの開始待ちの測定](halion-sonic-preload-2026-12-07.md#projectを開いてからの再生)

SonicはMIDI入力1ポート・16ch。空きSlotを予約できる曲なら、準備した別Slotで新しいノートを鳴らし、元SlotでNote OffとCC64を処理する方式を試せる。前回の独立試験で左右に分けた2Slotは対応する単独対照と全サンプル一致した。16パートを同時に使う曲では空きSlotを前提にできない。まず対象を明示したうえで、既存のGMドラム、単体Program、Mute／Solo、途中再生、オフライン書き出しとの共存を確認する。[Sonicの空きSlot試験](halion-sonic-preload-2026-12-07.md#演奏中のband切り替え)

HALion 7のVST3はイベント入力A〜Dを公開する。Producerの追加イベント配送はポートBまでで、B1はローダー、B2〜B16は切替に使う。16パート超や空きSlotの拡張はC／Dのノート、CC、ペダル、停止、保存・復元を試してから扱う。[ProducerのVST3ポート対応](../../cmake/patches/juce-vst3-midi-ports.patch) · [切替Slotの運用](halion-band-slots-2026-12-07.md)

HALion 7の既存Luaローダーを拡張すれば、対応するSlotや出力をProducerから指定する余地がある。LuaでAUXバスの列挙、Reverbの生成、Slotの出力先変更は観測済み。Sendモジュールは以前試した公開名で生成できていない。まず使う公開ノブをProducerから操作する。エフェクトの構成を自動で作る機能は、対応型とMultiの互換性を確認してから加える。[Luaのバスとエフェクト](https://steinbergmedia.github.io/halion-script-api/HALion-Script/pages/Bus.html) · [AUXのLua試験](halion-mixer-2026-12-07.md#aux-sendとreverb-mix)

## 奏法と音符ごとの表現

キースイッチやMIDI CCを **Legato** や **Pizzicato** などの奏法名で選ぶレーンは、既存のMIDI配送を使って始められる。音色ごとに割り当てを保存し、Band切替と途中再生で再設定する。Temporary Keyswitchを使う場合は発音ノートとの順序やNote Offも必要。今回の鍵盤中心の試験Multiでは、両製品からVST3の **IKeyswitchController** と **INoteExpressionController** 自体を取得できたが、測定したチャンネルで奏法やNote Expressionの一覧は得られなかった。対応ライブラリで列挙と音の変化を追試するまでは、手動登録が成立する範囲。[HALion 7のKey Switch Remote](https://www.steinberg.help/r/halion/7.5/en/halion/topics/midi_modules/key_switch_remote_r.html) · [SonicのExpression Maps](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/editing_layers/expression_maps_c.html) · [VST3のNote ExpressionとKeyswitch](https://github.com/steinbergmedia/vst3_pluginterfaces/blob/4f547e8e102b47de4a8b8aaf343c73b700786372/vst/ivstnoteexpression.h)

後続の独立ホスト試験でも奏法一覧は取得できなかった。標準のNote Expressionイベントを送ると、両製品で同音高の2音を別々のIDで制御できた。ProducerのSequenceに音量とパンの編集を追加し、両製品の再生とWAVに接続した。[実機照会と音符ごとの発音](halion-expansion-note-expression-2026-12-08.md)

音符単位のピッチ、パン、フィルターなどを編集する場合は、同じ音高が重なっても別のNote IDを維持し、現行のMIDIポート補助に加えてNote Expressionイベントを音源へ渡す。HALionのMPEは別の候補だが、複数のMIDIチャンネルを1つの演奏パートで使うため、共有16パートの割り当てと調整が必要。[HALionのMPE](https://www.steinberg.help/r/halion/7.5/en/halion/topics/midi_editing_and_controllers/mpe_editor_r.html)

## 証拠と検証範囲

公開インターフェースとバスの列挙、分離した出力とSonicの音量は以前取得して固定したSteinberg SDK 3.8.1の独立ホストを拡張して検証した。SonicのReverb.Mixの表示値は既存のJUCE試験ホストで照合した。製品Releaseについてはコード照合と既存の受入記録を用いた。今回の追加出力とSonic公開音量の測定は、独立ホストの音声処理とWAVまで。測定結果、WAV、独立ホストの差分生成と照合用のソース、ログは外部アーカイブに保管した。[SDKの来歴](halion-vst3-sdk-juce-2026-12-07.md) · [照合結果](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-extension-2026-12-08.j4iOUP/verified.json) · [チェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-extension-2026-12-08.j4iOUP/SHA256SUMS)
