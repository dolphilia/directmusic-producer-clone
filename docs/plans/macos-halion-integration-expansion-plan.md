# macOS版ProducerのHALion連携拡張計画

2026-12-08策定。現行Releaseの共有16パートを基に、Producer内で音量・パン・エフェクトを調整し、曲中の変化を編集して、パート群ごとのWAVまで作れるようにする。HALion 7から製品経路を整え、HALion Sonic 7は同じ画面と保存方式で、実機で確認できた操作を順に有効にする。[採用した調査結果](../development/halion-integration-opportunities-2026-12-08.md) · [共有ラックの設計](../decisions/0011-halion-default-instrument.md) · [現行利用ガイド](../guides/halion/README.md)

## 実施順序

| 段階 | 利用者ができるようになること | 初回の受入条件 | 2026-12-08時点 |
| --- | --- | --- | --- |
| 0. 比較基準 | 現行の曲をそのまま再生し、比較対象を得る | 4小節のガイド曲と16パートの試験曲を別起動から再生・書き出しできる | 両製品の基本再生、混在Project、HALion 7のCCとReverbを採取済み。発音と残響を照合できるSonicのReverb試験Multiを保存済み |
| 1. ミキサーとパラメーター選択 | Producerの画面で各パートを調整し、公開ノブをCCまたは専用レーンで動かす | 両製品でパートと共有Reverbを調整し、保存後と範囲WAVで再現する。エディターで動かしたノブを選択中のレーンへ記録できる | 両製品のミキサー、名前付きCC、専用レーンとノブの記録を実装。Slot音量と共有Reverbを別起動で照合し、Slot音量では折り返し中の記録、取消しとUndoも確認した |
| 2. 追加出力と分割WAV | HALion 1台のMainと追加出力を聴き、同じ演奏から複数のWAVを作る | HALion 7で楽器群とドラムを同時に別WAVへ出し、再起動後も分離する。共有AUXとSonicを追試する | HALion 7のピアノ・GMドラム・共有リバーブの3バスとSonicの2バスを別起動で照合。Layer／Zoneの独自出力、Band切替時の独自出力とB Slotの出力継承を確認した |
| 3. 音色の試聴と移行 | 確定前の試聴、使用中・最近・お気に入りからの選択、欠落の確認と再リンク | 試聴取消しでBandが元のまま演奏できる。移動したProjectの工場音色と単体Programを再演奏できる | 両製品で試聴の発音中・読込中のProject切替、画面での再リンク取消し・確定保存、別起動の発音を照合。HALion 7で同名の工場音色をライブラリ別に試聴・保存した |
| 4. Sonicの再生準備 | 準備済みの曲を早く再生し、空きSlotまたは対象パートの休符を使ってBandを切り替える | 初音の正しさ、準備済み時の待ち時間、保持音と切替先のPCMを対照と照合する | Multiの再利用とエディターからの変更、空きSlotと全Slot使用時の切替、保持音、途中開始、ループ、範囲WAVを照合 |
| 5. 奏法の選択 | LegatoやPizzicatoなどを名前で選び、曲中に配置する | キースイッチまたはCCで奏法が変わり、途中再生・ループ・WAVで再現する | 両製品で名前付き奏法とBand切替、途中開始、ループ、保存後のWAVを照合。Note Expressionの音量・パンをSequenceに接続し、両製品で重複音への個別配送、Band切替後の保持音、途中再生・ループ・WAVを照合した |
| 6. 統合受入 | 同じProjectで音色を選び、ミックスを保存し、全体とパート群のWAVを作る | 対象機能の組み合わせをReleaseで一巡し、ガイドと対応表を更新する | 両製品の新規Projectで標準音源設定、音色選択、パン・Send、追加出力、画面からの分割WAVを確認した。別起動で共有Reverb、Band切替、途中再生を照合した。既存のSoundFontと各音源の混在Projectを回帰確認した。Sonicで準備した途中開始音色の再利用、追加出力を保つ同一Slotの切替条件、8秒の休符での分割WAVを追試し、ガイドを更新した |

Sonicの開始・切替時間は、変更前に対照を採取する。各段階の実機結果はこの表と開発記録に追記し、対応する操作が受入条件を満たした時点で利用ガイドを更新する。[専用レーンの実装と照合](../development/halion-expansion-parameter-lanes-2026-12-08.md) · [ノブ操作の記録と再演奏](../development/halion-expansion-knob-acceptance-2026-12-08.md) · [追加出力の実装と比較](../development/halion-expansion-output-buses-2026-12-08.md)

## 実装単位と着手条件

標準音源として選んだHALion 7またはHALion Sonic 7を1台共有し、Band／Sequenceの各PChannelから演奏する。現行の16パートProjectと既存の音色参照を基準に、次の単位で進める。段階0の対照は再利用し、音色名や配線が変わる試験では変更前後を同じProjectの作業コピーから採取する。

| 実装単位 | 着手時にそろえるものと実装範囲 | 完了の判定 |
| --- | --- | --- |
| 1.3 ノブ記録の受入 | HALion 7のSlot音量を公開したMultiを用意し、編集通知の経路を確認する。両製品で既存カーブを入れたレーンを用意し、折り返しをまたぐ編集と、値が入ったテイクの取消しを試す | Slot音量が指定レーンに入り、別起動で音量差が出る。ループ前後に記録区間が分かれ、取消しでは元のSegmentと再演奏に戻る |
| 2.1 HALion 7の出力の受入 | 実装済みのMaster／Out 2と同一レンダーを使う。GMピアノをMaster、実際のドラムキットをOut 2、共有Reverbの戻りをOut 3へ配線する。Layer／Zoneに独自経路があるProgramも1つ用意する | ソロ区間、全パート、残響だけの区間で行き先を区別できる。別起動の全区間・範囲WAVで3本の長さが一致し、各バスとミックスを照合できる |
| 2.2 ポートBとSonicの出力 | HALion 7ではA／Bの対応Slotに同じ出力グループを設定し、必要に応じて既存Luaローダーを拡張する。Sonicではエディターで追加出力へ配線したMultiを保存して同じ受信経路を使う | HALion 7で切替前の保持音と切替後の発音が同じWAVに入る。SonicでHS Mainと追加出力が実際に発音し、Projectを開き直して分割を書き出せる |
| 3.1 音色一覧 | 同じ音色ブラウザーに使用中・最近・お気に入りの絞り込みを加える。BandとSequenceの双方から開き、区別には既存の音色参照とライブラリを使う | 同名音色を区別して選べる。分類と絞り込みを併用でき、再起動後も最近とお気に入りを復元できる |
| 3.2 確定前の試聴 | 3.1の選択に停止中の試聴を接続する。HALion 7は工場Programと単体Program、Sonicは登録済みGMと対応する単体Programを対象とする。予約できるSlotを先に確認する | 連続選択では最後の音色だけを試聴できる。Esc・閉じる・Play・Project切替で試聴を止め、Bandの保存値と通常再生を比較できる |
| 3.3 Project移行 | 3.1の音色識別を参照点検と再リンクにも使う。Project相対の単体Program参照を扱い、従来の絶対参照も読み込む。複数候補の再リンクはプレビュー後に確定する | 元フォルダを外した移行先から発音する。欠落、同名候補、取消し、確定後の別起動を検証し、参照の変更が選んだ文書に限られる |
| 4.1 Sonicの開始準備 | 同じSonic Projectで変更前の時間を採取する。開始点で必要な音色とMultiの配線を照合し、Projectを開いた時点の準備結果をPlayで再利用する。範囲書き出しは独立したラックで同じ音色選択と準備の判定を使う | 準備済みのPlayから初音までの時間が短くなり、PCMで正しい音色を確認できる。未準備、準備中のStop、開始位置・Multi変更後にも誤発音しない |
| 4.2 SonicのBand切替 | 空きSlotがある場合は先読みする。16パート使用中は、発音元で鍵盤とペダルを解除した後の休符を使って準備する | 旧音と新しい音の入りを独立対照と照合する。途中開始、ループ、WAVと、空きのない16パート・GMドラム付きの曲を確認する |
| 5.1 名前付き奏法 | 2種類以上の奏法があるProgramを両製品で用意する。キースイッチ／CCの登録と配置をSequenceの編集・保存・再生につなぐ | 同じ音高と強さで奏法差を確認できる。Band切替、同時刻のNote On、途中開始、ループ、別起動のWAVで正しい奏法が鳴る |
| 5.2 自動列挙とNote Expressionの判定 | 5.1で使用したProgramと対応を公表しているProgramを独立ホストで照会する。両製品で同音高の2音への個別配送を試す | 実機で列挙と片方の音だけの変化を確認できた経路は、Note IDの保持から製品へ接続する。確認できない経路は、版・Program・照会結果と利用可能な手動操作を記録する |
| 6. 統合Release | 両製品で受け入れた構成を、作曲・編集・保存・別起動・書き出しまで1つのProjectで一巡させる。旧Projectと混在音源も比較する | 両製品の対応表、利用ガイド、検証済みReleaseと再現資料をそろえ、通常画面・Core Audio callback・WAVで確認した範囲を記録する |

Sonic 7で追加出力を維持できる切替条件と、修正版で同じ途中開始位置を使ったときの待ち時間を記録した。[統合受入の記録](../development/halion-expansion-release-acceptance-2026-12-08.md) · [Sonicの修正と追試](../development/halion-expansion-sonic-prepared-split-2026-12-08.md)

## 0. 比較基準と試験曲の準備

- 実装着手時のHEAD、Releaseのビルド識別子、macOS、JUCE、両VST3の版とライブラリを記録する。調査基準は **4421fc95**、HALion 7／Sonic 7 **7.5.10.1206**。新しい候補で版が異なる場合は、初回の比較に使った版も併記する。[先行調査の版と測定](../development/halion-integration-opportunities-2026-12-08.md)
- ガイドの4小節を2パートの対照に使い、既存の16パートProjectを容量・Band切替・保持音の対照にする。HALion 7ではAUX FX 1のReverbを備えた作業コピー、Sonicでは発音を確認したGM Multiと、Reverbの前後で発音する試験Multiを用意する。曲頭、Band手前、Band直後、途中開始の範囲を共通の測定点にする。[ガイド曲の音声検証](../development/halion-guide-verification-2026-12-08.md) · [16パートの受入](../development/halion-integrated-release-2026-12-08.md)
- 既存Projectに対して、CC7／10／11、CC91、保存済みのCC102→Reverb.Mix、全区間・範囲WAVを実行する。標準HALion、明示的なDLS／別のプラグイン、Waveが同じ曲にある場合の基準出力も採る。対照は、決定的な音ではサンプル差、ゆらぎがある音では発音位置・左右レベル・倍音・残響で定義する。

## 1. ミキサーとパラメーター選択

### 1.1 最初に作る操作

**アドイン → プラグイン音源… → Default → HALion Automation…** の既存入口を使い、公開パラメーターの検索・選択から着手する。現在のパラメーター名、値・単位、所属Slot／ユニット、共有AUXかどうかを表示する。PChannelとCC102〜119を選び、現在のSequence Partにレーンを追加できるようにする。既存の割り当てや曲線との衝突は確定前に示す。パラメーターの再読込やレーン作成に失敗した場合は、割り当てとSegmentを編集前の状態に戻す。従来のテキスト入力と保存済みProjectも同じ割り当てから開けるようにする。[現在の設定画面](../../apps/desktop/src/appearance/PluginInstruments.cpp) · [汎用パラメーター画面](../../apps/desktop/src/appearance/PluginParameterEditor.cpp)

### 1.2 16パートミキサーとSonicへの接続

**表示** メニューの標準音源エディター付近にミキサーへの入口を置く。共有ラックを使うProjectで開けるようにし、16行にPChannel、現在のBandの音色、対象の編集位置、値を保存する先を表示する。明示的にDLSや別のプラグインが割り当てられたPChannelはその状態を表示し、HALionの操作を無効にする。[表示メニュー](../../apps/desktop/src/Main.cpp) · [既存ミキサーの実測](../development/halion-mixer-2026-12-07.md)

| 操作 | 接続と保存先 | ミキサーでの確認 |
| --- | --- | --- |
| Bandの基準値 | 既存のBand編集処理で有効なBandのVol／Panと設定フラグを更新する | PChannelと編集対象のBandを表示し、Undoで元の値と設定フラグへ戻ることを確認する |
| 曲中の値 | 編集位置と対象のSequence Partを明示し、CC7／10／11と対応するAUX Sendのレーンを利用する | 既存カーブとの重なりを確認して値を確定する。Band境界と途中開始で、その時点のBandとCCが配送されることを照合する |
| 共有AUXとエフェクト | AUXの構成と静的な値は標準音源エディターとProjectのMulti保存、曲中の公開ノブは名前付き割り当てを使う | パートのSendと共有エフェクトのMixを別の操作として表示する。公開先が変わった場合は割り当てを確認できるようにする |
| Mute／Solo | 既存の出力状態を読み書きし、同じPChannelのNote Offも既存処理に任せる | 2つの画面を開いて値が同期すること、新しい発音と保持音の扱いが従来と一致することを確認する |

最初は2パートの基準Vol／PanとMute／Solo、次に16パートの表示とSequenceのCC、最後に共有エフェクトの入口を接続する。HALion 7のポートB使用時も、編集の対象は元のPChannelとする。パート別レベルメーターは、段階2などで個別信号を確認できた経路に加える。[出力状態の既存実装](../../apps/desktop/src/appearance/OutputStatusToolbar.cpp) · [SequenceのCCレーン](../../apps/desktop/src/editors/SequenceControllerWindow_mac.mm) · [出力状態の受入](../development/reconstruction-gui-output-status-2026-11-12.md)

- VST3のクラス、ParamIDと公開名で対象を検証する。同名候補では所属ユニットやSlotを手掛かりに選び、曖昧な対象は再割り当てを求める。Program、Multi、音源の変更や再起動でメタデータを読み直す。公開名が別のつまみに変わった場合は既存ルートを無効として表示し、そのノブへの配送を止める。プラグインの照会と一覧の更新は音声コールバック外で行う。
- HALion 7で、2パートのCC7・10・11とAUX 1のSend、共有Reverb Mixを順に変える。相手側のパートを対照とし、ポートBへの切替後も同じPChannelの操作が届くことを確認する。取消し・Undo／Redo、ProjectとSegmentの保存、別起動、途中開始、ループ、範囲WAVを照合する。
- Sonicでは、画面での有効化、Projectのルート検証、プラグインのメタデータ更新通知の3箇所をそろえる。工場GM Multiで **S1 Volume** とch 2の対照を再現し、パート操作の受入を先に行う。共有AUXはエディターでReverbを作り、公開名を割り当てたMultiを保存する。別起動の通常Releaseで同じノートとSendを用い、Reverb Mixだけを変えたWAVの残響を比較する。調査時点ではSonicの音量のPCMと、Reverb Mixの公開名・値の変更を独立ホストで確認している。[Sonicの実測と残る条件](../development/halion-integration-opportunities-2026-12-08.md#ミキサーとオートメーション) · [Steinbergの割り当て手順](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/automation/automation_setting_up_c.html)

### 1.3 パラメーター専用レーンとノブ操作の記録

専用レーンは既存のParameter Controlトラックを使い、VST3のクラス、ParamID、公開名とPChannelをSegmentに保存する。正規化した0〜1の値を、再生ブロック内のサンプル位置を添えてVST3の変更キューへ送る。SMFに渡す操作には既存のCCレーンを使う。HALion 7とSonic 7で専用レーンによるWAVを採取済み。Sonic 7では途中開始でカーブ上の値を復元し、Core Audio callbackの折り返しで段差を再適用した。[VST3の変更キュー](https://github.com/steinbergmedia/vst3_pluginterfaces/blob/4f547e8e102b47de4a8b8aaf343c73b700786372/vst/ivstparameterchanges.h) · [専用レーンの実装と照合](../development/halion-expansion-parameter-lanes-2026-12-08.md)

#### ノブ操作を記録する順序

1. **編集通知の実機確認。** 両製品のS1 Volumeと共有Reverb.Mixをエディターで動かし、VST3の `beginEdit`／`performEdit`／`endEdit` の通知と公開IDを採取する。同じ値を専用レーンや名前付きCCから再生した場合と、Multiを復元した場合も記録する。固定JUCEではエディター由来の値と同期由来の値が共に汎用リスナーへ通知されるため、記録入口はVST3の編集通知に置く。ドラッグと数値入力で通知の形が違う場合も実測する。
2. **記録先と時刻。** 選択中の専用レーンを明示的に記録待機にする。待機画面にSegment、公開名、PChannelを表示する。再生中の一致するParamIDだけを、現在のTransport位置と合わせて取り込む。入力時刻は演奏中のテンポとループ位置から音楽時刻に変換する。折り返しをまたいだジェスチャーは、境界の前後で分ける。同じ時刻に複数の値が来た場合は最後の値を使う。
3. **確定と復元。** 操作した区間に既存カーブがある場合は、変更範囲を確認してから適用する。操作区間ごとに点列をカーブへ変換し、確定したテイクをSegmentの1回のUndoで戻せるようにする。停止でテイクを確定でき、取消しでは編集前に戻る。Projectの閉鎖、標準音源の変更、公開先の再解決が起きた場合は、元のレーンに確定できるかを検証してから適用する。音声コールバックは文書操作を行わない。
4. **受入。** 両製品でドラッグと一度の値変更を記録し、保存した正規化値と位置を確認する。別起動の全区間・途中開始・ループ・範囲WAVで再演奏し、対象外のパートを対照にする。記録待機のまま既存カーブとCCだけを再生するとテイクが空で、取消しとUndoの後は元のSegmentを再演奏できることを確認する。S1 Volumeと共有Reverb.Mixでこの結果を揃えてから段階1を閉じる。

両製品で共有ReverbとS1 Volumeのドラッグと単発変更を保存した。S1 Volumeは、折り返しの前後に分かれたカーブ、重複範囲の確認、途中開始とループ、全区間・範囲WAVを通常Releaseで照合した。実際に値が入ったテイクの取消しと、確定後の1回のUndoは、編集前のSegmentと再演奏のPCMに一致した。既存カーブと名前付きCCの再生だけではテイクが空になることを両製品で確認した。[ノブ記録の実装](../development/halion-expansion-knob-recording-2026-12-08.md) · [実機追試](../development/halion-expansion-knob-acceptance-2026-12-08.md)

## 2. 追加出力を受けて分割WAVにする

- HALion 7で、エディターから楽器群をMain、ドラムをOut 2へ送る最小構成を先に作る。Producerは対象のステレオバスを表示し、ライブのミックスと、同じレンダーからのバス別WAVに接続する。プラグインの処理結果を各バスから取り出し、同じ区間を別々に再演奏して合成する必要のない構成にする。初期のバス割り当てはHALionのMultiで保存し、Producerは受信バスと書き出し対象・表示名をProjectに保存する。既存Projectはメイン出力で復元して従来のミックスを再演奏できるようにする。[追加出力の実測](../development/halion-integration-opportunities-2026-12-08.md#追加オーディオ出力とwav) · [既存のBuffer別WAV収録](../development/reconstruction-gui-file-output-2026-11-12.md)
- 対応するバスは開始前に解決し、コールバックで使うバッファを準備する。ステレオ2系統から始め、共有AUXをOut 3へ送る3系統を追加する。Slotの設定に加え、Program内のLayer／Zoneで独自出力が設定されている場合を検査する。同じ論理パートがポートAからBへ移る場合は、旧Slotの保持音と新Slotの両方が同じ出力グループに入るようにする。休符中の再利用判定では、メイン以外の使用中バスに残る音も扱う。[HALionのSlot出力とLayer／Zone](https://www.steinberg.help/r/halion/7.5/en/halion/topics/managing_sounds/slot_controls_r.html) · [HALionの休符中Slot再利用](../development/halion-silent-slot-reuse-2026-12-07.md)
- **受入条件。** Mainだけ、Out 2だけ、両方の3条件でライブとWAVを照合する。追加バスに送ったパートがメイン出力に重ならず、各WAVの開始位置、無音区間、フレーム数がそろう。合算はクリップ前のレベルで比較する。保存・別起動、全区間・範囲、保持音、共有AUX、書き出し取消しと再試行まで確認する。Sonicは同じ2系統の実機試験で追加バスの有効化・発音・保存後の復元を確認してから同じ入口を有効にする。

接続順は、ラックによるバス列挙と有効化、同一処理ブロックからのステレオ2系統の取り出し、ライブのミックス、同一レンダーからの書き出し、設定画面とProject保存とする。書き出しでは、指定したバスを一時ファイルに揃えてから確定し、取消し・失敗後に再試行できることを確認する。番号だけで照合できなくなった追加バスは状態を表示し、保存値を保持する。HALion 7の2系統を受け入れた後、同じ経路で共有AUXとSonicを照合する。

統合受入後のReleaseで、通常画面からミックスと3バスの書き出しを処理中に取り消した。一時ファイルが除去され、名前の競合では既存ファイルを保持した。競合を解消すると同じ出力先に4本を書き出せた。[分割WAVの取消し・競合・再試行](../development/halion-expansion-output-buses-2026-12-08.md#最新releaseの画面で分割wavを取り消して再試行)

HALion 7の合成音色2スロットから、一度のレンダーでMaster、Out 2、ミックスのWAVを生成した。範囲WAV3本は全区間の対応サンプルと一致した。モニターの切替、旧Project、欠落したバスの拒否も照合した。Sonic 7はGM MultiのSlot 1をOut 2、Slot 2をMainに設定し、Projectを保存した。別起動のWAVで対象Slotの分離、合算、範囲を照合し、Core Audio callbackでも両Slotの発音を確認した。[追加出力の実装と比較記録](../development/halion-expansion-output-buses-2026-12-08.md)

ポートA／Bの出力は、まず同じMultiに保存した経路で検証し、Programをロードした時点で経路が変わる場合や、切替先が動的に選ばれる場合にローダーを拡張する。切替先Slotの準備完了はProgramと出力先を照合してから返す。旧Multiで経路を確認できない場合は、現在の配線と設定が必要なSlotを表示する。独自のLayer／Zone出力と共有AUXはそれぞれ単独の発音・残響で確認する。[Luaローダー](../../apps/desktop/assets/HalionLoader.lua) · [HALionのSlot出力](https://www.steinberg.help/r/halion/7.5/en/halion/topics/managing_sounds/slot_controls_r.html) · [Sonicのルーティング](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/mixing/hs_routing_c.html)

HALion 7は、Masterのピアノ、Out 2のGMドラム、Out 3の共有リバーブを同一Projectの保存・別起動・全区間・範囲WAVで照合した。AUXはHALionのMixerで設定する。ProducerがB2を動的に割り当てたときに、B2の元のOut 5から、A1と同じOut 4に切り替えられることも照合した。旧Multiでは保存済みの配線を保ち、出力の確認が必要なSlotをステータス欄で示す。LayerをOut 2へ、同じLayer内のZoneをOut 3へ直接送るProgramで、保存・別起動、各バスのモニター、全区間・範囲WAV、Band切替前後の保持音と配線を照合した。[GMドラム、共有AUX、ポートBの実測](../development/halion-expansion-output-buses-2026-12-08.md#halion-7のgmドラム共有auxとポートb) · [動的に選ばれたB Slotの出力継承](../development/halion-expansion-output-buses-2026-12-08.md#動的に割り当てたb-slotの出力継承) · [Layer／Zoneの実測](../development/halion-expansion-zone-outputs-2026-12-08.md)

## 3. 音色の試聴とProject移行

- 既存ブラウザーに **使用中の音色／最近使った音色／お気に入り** を加える。使用中はProjectの参照から求め、最近とお気に入りは利用者の設定に保存する。名前が同じ音色はライブラリと識別子で区別し、既存のCategory、Style、GMの絞り込みを組み合わせられるようにする。
- 確定前の試聴はまず停止中に提供する。別Slotを使えるか判定し、その曲が必要とする音色と切替用Slotを確保した上で試聴する。連続選択では最新の要求を使い、閉じる・取消し・Project切替の際に試聴音を解放する。確定したときだけ既存のBand編集に反映する。
- Project内の工場ライブラリ、ローカルProgram、SonicのGM番号と名前の状態を一覧で確認できるようにする。Projectと一緒に移した単体Programの相対参照を扱い、旧来の絶対参照を読めるようにする。見つかった候補を表示し、同名や複数候補は利用者が選んで一括確定する。Sonicでは登録済みのGM名と互換の単体Programを使う。[既存ブラウザーと移行の候補](../development/halion-integration-opportunities-2026-12-08.md#音色ブラウザーとproject移行)
- **受入条件。** 両方の入口で同名音色とローカルProgramを試聴し、取消し後のBandと音を比較する。Projectの複製を別フォルダへ移して開き、単体ファイルの欠落と再リンク、工場ライブラリの欠落表示、競合候補の手動確定を確認する。保存後に別起動から同じ音色で発音する。

一覧と絞り込み、停止中試聴、参照復旧の順に接続する。試聴で予約できるSlotがないときは、画面に理由を示し、選択と確定はできるようにする。Projectの移動試験では、元フォルダを参照できない条件も作り、複製先のファイルで再演奏できることを確認する。

使用中・最近・お気に入りはBandとSequenceの共通ブラウザーに接続した。HALion 7とSonic 7で、両方の入口から音色を選んで保存し、別起動で3つの一覧を照合した。Sequenceから確定した音色は、保存後の再書き出しでもPCMで確認した。[使用中・最近・お気に入りの実装と照合](../development/halion-expansion-browser-collections-2026-12-08.md)

停止中の試聴は、編集中のMultiを複製して、演奏と切替のために確保したSlot以外へ音色を読み込む。選び直しや取消しで保留中の要求を無効にする。両製品の工場音色と単体Programを通常Releaseで試聴し、BandとSequenceの両方の入口を照合した。試聴の発音中と次の読込中に別Projectを開いた4ケースで、切替後の無音、新Projectの再生、旧Projectのファイルのバイト一致を確認した。HALion 7の同名工場音色は両方の入口でAnimaとEagleを区別して試聴し、それぞれのURIを保存した。Sequenceでは名前検索と分類を組み合わせて1行に絞り込んだ。[確定前の試聴の実装と照合](../development/halion-expansion-browser-audition-2026-12-08.md) · [Project切替と同名音色の追試](../development/halion-expansion-project-switch-relink-2026-12-08.md)

Project内の単体Programを相対パスで保存し、再生準備、音色ブラウザー、WAV書き出しで所属Projectから解決する。Projectの複製は同梱した単体Programもコピーする。保存先を変更したときは子文書を新しい保存先に作り、元と同じProgramへの参照を保つ。両製品で元のパスを外した移行先のCore AudioとWAVを照合した。[単体Programの移行手順](../guides/halion/save-export.md#単体programをprojectと一緒に移す) · [実装と検証結果](../development/halion-expansion-project-program-paths-2026-12-08.md)

**表示 → HALion 音色参照…** で工場音色、単体Program、SonicのGM番号・名前を点検する。検索で見つかった同名候補と個別に指定したファイルを確認し、選択した参照だけを一括で更新できる。両製品の画面で工場音色とファイルの欠落、同名候補、取消し、Segmentだけの再リンクを照合した。Sonicの追試では選んだファイルだけを置いた複製先から開き直し、通常Releaseで発音を確認した。[参照点検と再リンクの手順](../guides/halion/save-export.md#欠落した音色を探して再リンクする) · [検証記録](../development/halion-expansion-relink-2026-12-08.md) · [Sonicの画面と別起動の追試](../development/halion-expansion-project-switch-relink-2026-12-08.md#sonic-7の参照点検から再リンクする)

- 音色参照は既存の `HalionProgramReference` とSonicのGM割り当てを起点とする。使用中の一覧にはBand、Segment内のBand、Style／Motifの所有Bandを含める。相対パスは参照を所有するProjectの場所から解決し、保存先変更時は同じ実体を指すよう更新する。音色準備、自動／手動の再リンク、書き出しで同じ解決規則を使う。[BANDの音色参照](../../modules/formats/include/producer/formats/band.h) · [既存の音色ブラウザー](../../apps/desktop/src/editors/HalionProgramBrowser_mac.mm)
- 試聴Slotを使う条件は、演奏・準備・切替用の予約と重ならず、停止時に試聴音を解放できること。連続選択後に古いロード完了が届いても、その結果で新しい選択や開き直したProjectを変更しない。予約の解放と再リンクの取消しを別々に試験し、確定した参照だけを既存の編集履歴に載せる。

## 4. Sonicの開始準備とBand切替

開始位置のGM音色と単体Programを並行して準備し、保存済みMultiの再利用を実装した。同じ試験曲で起動直後のPlayから初音までの中央値は13.197秒から8.478秒、準備して保存したProjectの別起動では3.134秒になった。準備後にPlayした場合は7.28 msだった。[Sonic 7の計測と初音の照合](../development/halion-expansion-sonic-start-2026-12-08.md)

統合受入後のReleaseで同じ曲を5回ずつ計測した。Projectを開いてすぐのPlayからGMオルガンの初音は中央値10.764秒。準備後のPlayでは14.3 msで、1秒以内の条件を満たした。空きSlotを先読みするこの曲は一時的な音色を入れる前のMultiを保存し、別起動ではGM音色の準備が再び入った。[統合受入後の再計測](../development/halion-expansion-sonic-prepared-split-2026-12-08.md#曲頭の待ち時間の追試)

オルガンを保存したMultiでピアノを選ぶ途中開始を修正した。Band境界で5回、境界の1 tick後で3回、別起動の初音がピアノの対照と一致した。準備後のPlayから初音は11.95 ms。準備中の停止と、オルガンを保存したMultiからピアノを書き出す全区間・範囲WAVも照合した。[途中開始の修正と照合](../development/halion-expansion-sonic-mid-start-2026-12-08.md)

エディターでオルガンのMultiを読み込んだ場合にも、次のPlayでBandのピアノを準備する。エディターを表示したままの場合は変更後の初音まで5.513秒、同じ状態での再再生は13.0 ms。エディターを閉じてからのPlay、保存後の通常Releaseの別起動、範囲WAVもピアノの対照と一致した。[エディターからのMulti変更](../development/halion-expansion-sonic-editor-multi-2026-12-08.md)

空きSlotがあるProjectで、Band境界のピアノとペダルで保持したオルガンを同時に確認した。途中開始、有限ループと範囲WAVでも確認した。全Slot使用時は、鍵盤とペダルを解除した後の休符で同じSlotにGM音色を準備する。保存済みオルガンからピアノへの切替、有限ループと範囲WAV、ch 10のGMドラムの維持を照合した。解除後の休符が約5.3秒の対照では旧音色が残った。最新Releaseでは、演奏中のMuteとch 10のSoloで保持音が止まり、ドラムが同じレベルで鳴ることも確認した。[空きSlotの切替](../development/halion-expansion-sonic-band-switch-2026-12-08.md) · [全Slot使用時の休符と切替](../development/halion-expansion-sonic-occupied-rest-2026-12-08.md)

- 最初に待ち時間のうち、Projectを開く時間、ラックの復元、開始音色の準備、PlayからTransport開始、最初の正しいPCMを分けて測る。現行の5秒判定は、必要なProgram Changeを新たに送った条件の比較基準とする。
- 開始位置のBand、音色参照、16chの配線、保存済みMulti、プラグイン版を照合し、適合する準備済み状態を再利用する。復元に必要なGM登録、プログラムのファイルや更新状態が変わった場合は再準備する。先読みの進行状況と、Playを待っている音色を表示する。
- 曲中切替は、空きSlotを予約できる場合に別Slotを先読みする。新しいノートと元のSlotで鳴り続ける音を追跡し、Note Off・CC64解除・停止を発音元に届ける。16パートを使用中の場合は、次のNote Onの前に実時間で約6秒の余裕があれば、対象Slotの鍵盤とCC64の解除を待ってから切り替える。ch 10のGMドラムと単体Programも対照に含める。[先読みと空きSlotの実測](../development/halion-sonic-preload-2026-12-07.md)
- **受入条件。** 初回、準備済み、連続Play、Stopによる取消し、開始位置変更、途中再生、範囲WAVを比較する。初音のオルガンとピアノの差などをPCMで判定し、準備済みの条件で短縮した時間を記録する。空きSlotのない曲でも誤ったSlotを変更せず、保持音と後続のドラムが鳴ることを確認する。

既存版と同じProject、開始点、オーディオ設定で初回と準備済みをそれぞれ測り、Playから最初の正しいPCMまでの中央値と範囲を残す。先読み完了がPlayより前に移った場合は、Projectを開いてから準備が整うまでの時間も併記する。空きSlotでの曲中切替は、準備済み状態の再利用を受け入れてから接続する。

- 計測の初回目標は、曲頭に対照音を置いたProjectで、準備済みのPlayから最初の正しいPCMまでの中央値を **1秒以内** にすること。初回・準備済みを各5回測り、Projectを開く処理、準備、Transport開始、初音の時刻を分けて採取する。音色の準備完了を確認できる条件でだけ待機を短縮し、音色・Multi・配線の再照合が必要な場合は既存の準備経路へ戻す。PCMで初音の音色を判別できる対照を使う。[従来のSonicの計測](../development/halion-sonic-preload-2026-12-07.md) · [現行の準備処理](../../apps/desktop/src/appearance/PluginInstruments.cpp)
- 先読みするSlotはPChannelと曲中の音色変更に予約し、旧Slotと新Slotに必要な音量・パン・Send・奏法を適用する。同じSlotの準備時間を取れない場合は通常のGM切替を使い、必要な休符を状態表示に出す。空きSlotがない状態でも、保持音、CC64解除、Stop、Mute／Solo、ch 10ドラムの配送を照合する。

## 5. 奏法を名前で選ぶ

- 検証用に奏法が2種類以上あるProgramを両製品で選ぶ。最初は既存のMIDIで送れるキースイッチやCCに、利用者が奏法名を登録する。Sequenceの対象パートとProgramごとに割り当てを保存し、対象音符と同じ開始時刻にある場合は奏法指定を先に適用する。保持型キーの解除や、ループの先頭で使う奏法の復元も扱う。[HALionのKey Switch Remote](https://www.steinberg.help/r/halion/7.5/en/halion/topics/midi_modules/key_switch_remote_r.html) · [SonicのExpression Maps](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/editing_layers/expression_maps_c.html)
- **受入条件。** 音高と強さをそろえた音符で、2つの奏法が意図したタイミングで鳴ることをWAVで確認する。同じ曲でBand切替、途中再生、ループ、保存と別起動を照合する。音色を入れ替えたときに以前の奏法が誤送信される条件も比較する。
- 奏法の自動列挙とNote Expressionは独立ホストで照会・測定した。両製品の **Harpsichord Key Switch** でキースイッチ数は `0`、Note Expression数は `-1`。奏法名はMIDIキー・CCの手動登録で扱う。標準のNote Expressionイベントは発音ごとのVST3 IDに送り、同じ音高が重なる場合も音量・パンを個別に変えられる。通常Releaseで編集・保存・別起動、Band切替後の発音、途中再生・ループと範囲WAVを検証した。[照会と実機検証](../development/halion-expansion-note-expression-2026-12-08.md) · [音符単位の操作](../guides/halion/sounds.md#sequenceの音符ごとに音量とパンを変える)

手動登録の最小項目はProgram、PChannel、奏法名、MIDIキーまたはCC番号と値、保持型かどうかとする。発音時の順序は、対象Programの切替、奏法の配送、演奏ノートの順にそろえる。途中開始やループの境界では有効な奏法を復元し、保持型の解除は元のSlotへ送る。Programに対応しなくなった割り当ては表示を残して配送を保留する。[再生イベント順序](../../modules/engine/include/producer/engine/playback_event_order.h) · [HALionのKey Switch Remote](https://www.steinberg.help/r/halion/7.5/en/halion/topics/midi_modules/key_switch_remote_r.html) · [Sonicのオペレーションマニュアル](https://archive.steinberg.help/halion_sonic/v7/ja/HALion_Sonic_7_Operation_Manual_ja.pdf#page=61)

Sequenceのパート別ダイアログから奏法の登録、値の変更、発動と保持型の解除位置を編集できる。SonicのCC11の2つの名前付き設定を通常Releaseの画面から保存・再読込し、別起動のWAVを対照と照合した。両製品の **Harpsichord Key Switch** では、同じ音高とベロシティでMIDIキー22と24の差をWAVで確認した。Bandが異なる位置の奏法を除いた対照と結果がバイト一致し、途中開始とループの発音もCore Audio callbackで確認した。[操作と検証記録](../development/halion-expansion-sequence-articulations-2026-12-08.md) · [利用ガイド](../guides/halion/sounds.md#sequenceに名前付きの奏法を置く)

## 6. 統合受入と公開判断

2026-12-08に段階0〜6の受入を完了した。両製品の通常画面、Core Audio callback、WAVと既存Projectの回帰結果を照合した。最終Releaseの全CTestは166件通過した。[統合受入の記録](../development/halion-expansion-release-acceptance-2026-12-08.md) · [製品別の対応表](../guides/halion/README.md#halion-7とhalion-sonic-7)

- 通常のmacOS Releaseから、新規ProjectでHALionを選ぶ。GMピアノとドラム、GM外のProgram、Band切替、パート別のパンとSend、共有Reverb、分割WAVを同じProjectで照合する。別起動と途中開始も試す。Sonicは同じ手順の対応範囲を確認し、ガイドで両製品の操作と条件を示す。
- 既存のHALion Projectと一般のSoundFont／DLS／Wave／個別プラグインを含むProjectを回帰確認する。変更した機能のCTestと最終Releaseの全CTestを実行し、構成・ビルド・起動、通常画面、Core Audio callback、WAVをそれぞれ記録する。配布向けの対応表には、製品別に音色選択の入口、準備・切替の条件、パラメーターの制御、出力と奏法の実測範囲を載せる。[開発と検証の入口](../development/building.md)
- 画面とVST3の接続はデスクトップ側に置き、エンジン・音楽モデルには必要な汎用の再生データだけを渡す。既存のエディター、保存、TransportとWAV出力を再利用する。ビルドと作業コピーはRTL9210B-CG、完了した証拠はCT2000X8へ置く。各段階の証拠を開発記録にまとめ、この計画と利用ガイドを更新する。[配置と依存方向](../architecture/repository-layout.md) · [外部ディスクの手順](../development/external-storage.md)

HALion 7のポートC／Dで16パートを超える運用、Luaからのエフェクト構成の自動生成、Sonicの任意の工場Programの直接選択は追加試験候補とする。それぞれノートとCCの配線、構成の保存・復元、対象Slotの発音を確認できた時点で製品計画に加える。[調査で確認した公開範囲](../development/halion-integration-opportunities-2026-12-08.md)

## 実装で使う既存の入口

| 段階 | 変更を始める箇所 | 段階ごとの確認 |
| --- | --- | --- |
| 1 | パラメーターの選択・保存、BandとSequenceの編集、出力状態を接続する。[PluginInstruments](../../apps/desktop/src/appearance/PluginInstruments.cpp) · [Session](../../modules/project/src/session.cpp) · [メニューと編集](../../apps/desktop/src/Main.cpp) | `project_session`、`controller_render`、`plugin_shared_midi_channels`。実機で割り当て、取消し、保存・別起動、範囲WAV |
| 2 | ラックのバス出力を共通のミックスと分割書き出しへ渡す。[PluginRack](../../apps/desktop/src/playback/PluginRack.cpp) · [AudioExport](../../apps/desktop/src/playback/AudioExport.cpp) | `plugin_shared_midi_channels`、`transport_audio_path`、`wave_export_cancel`。実機でバスごとのWAVと合算、A/B切替を照合 |
| 3 | 既存の分類検索と音色識別子を使い、試聴と参照復旧を接続する。[音色ブラウザー](../../apps/desktop/src/editors/HalionProgramBrowser_mac.mm) · [音色索引](../../apps/desktop/src/playback/HalionPresetCatalog.cpp) | `project_reference_recovery`。両製品で試聴の取消し、移動と欠落の再現、再リンク後のPCM |
| 4 | 開始音色の準備とMIDI配送をライブ・書き出しで共用する。[PluginInstruments](../../apps/desktop/src/appearance/PluginInstruments.cpp) · [PluginRack](../../apps/desktop/src/playback/PluginRack.cpp) | `plugin_shared_midi_channels`、`transport_launch_cancel`。Sonicで待機時間、初音、保持音とStopを測定 |
| 5 | 既存のSequence編集とMIDI配送を使い、音符単位の表現を発音ID付きのVST3イベントへ渡す。[音符単位の編集](../../apps/desktop/src/editors/SequenceNoteExpressionWindow_mac.mm) · [共有ラックの配送](../../apps/desktop/src/playback/PluginRack.cpp) | `sequence_edit`、`controller_render`、`sequence_note_expression`、`note_expression_playback`。奏法の順序、重複音への個別配送、ループの再適用、別起動の発音 |

CTestは保存形式と配送の回帰を確認する。HALion実機の発音は各段階で別途記録する。段階1.1は製品のダイアログを組み込んだ検証アプリで割り当て、取消し、旧テキスト入力を操作し、製品Releaseの別起動から全区間と範囲のWAVを照合済み。段階1.2は、新しいミキサーでBandとSequenceを編集し、両製品で別起動後のWAVを照合した。SonicのSlot音量と共有Reverb、Core Audioでの途中再生・折り返し、HALion 7のポートB切替後のパンとExpressionを確認した。段階1.3は専用レーンとノブの実機記録を両製品に接続した。[比較基準と操作検証](../development/halion-expansion-baseline-and-automation-2026-12-08.md) · [16パートミキサーの実装記録](../development/halion-expansion-mixer-2026-12-08.md) · [Sonicの名前付きパラメーターとReverb](../development/halion-expansion-sonic-automation-2026-12-08.md) · [専用レーンの実装と照合](../development/halion-expansion-parameter-lanes-2026-12-08.md) · [ノブ操作の実機記録](../development/halion-expansion-knob-recording-2026-12-08.md)
