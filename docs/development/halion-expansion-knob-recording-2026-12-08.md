# HALionエディターのノブ操作記録

2026-12-08。macOS 15.8.3 arm64、JUCE 9.0.5、HALion 7／HALion Sonic 7 VST3 7.5.10.1206。標準音源1台を使うProjectで、再生中のエディター操作をParameter Controlレーンに記録した。[連携拡張計画](../plans/macos-halion-integration-expansion-plan.md#13-パラメーター専用レーンとノブ操作の記録)

## 実装

専用レーンのメニューから **Arm Knob Recording** を選ぶと、標準音源のエディターを開き、Segment名、公開パラメーター名、PChannelをステータスバーに表示する。固定JUCEのVST3ホストが受ける `IComponentHandler::beginEdit`／`performEdit`／`endEdit` を取り込み、現在の音源インスタンスとParamIDが一致するときに、Transportが公開する音楽時刻で記録する。ドラッグの間は、そのパラメーターの専用レーンからの配送を一時的に止めてノブ操作を聴けるようにする。[VST3の編集通知](https://steinbergmedia.github.io/vst3_doc/vstinterfaces/classSteinberg_1_1Vst_1_1IComponentHandler.html) · [JUCEホストへの接続](../../cmake/patches/juce-vst3-midi-ports.patch)

同じtickでは最後の値を使い、ドラッグ中の値を直線で結ぶ。折り返しの前後でカーブを分け、同じ区間を再び操作した場合は後のテイクの値を使う。単発の操作は段差として保存する。停止時に既存カーブと重なれば置き換える曲線数と範囲を表示し、確定したテイクをSegmentの1回のUndoで戻せるようにした。変更のないテイク、記録取消し、音源または文書の変更で適用できなくなったテイクはステータスバーに結果を表示する。[テイクの組み立て](../../apps/desktop/src/playback/ParameterTake.h) · [Segmentへの反映](../../modules/formats/src/param_control.cpp)

## 編集通知と保存

製品UIを組み込んだ検証アプリでレーンを指定し、実際のHALionエディターへポインターイベントを送った。採取した通知と保存済みSegmentの `prcc` を比較した。

| 製品と対象 | 操作と編集通知 | 保存できたカーブ |
| --- | --- | --- |
| Sonic 7　S1 Volume（ID 2） | Slot 1の音量を1回変更。2,933 tickで0.95 | 2,933 tickの段差。1回のUndo後にそのレーンのカーブは0件 |
| Sonic 7　Reverb.Mix（ID 303169536） | 共有Reverbのノブを1回ドラッグ。20件の値を採取 | 918〜2,359 tickの19区間。0.965から0.270へ変化 |
| HALion 7　Reverb.Mix（ID 303169537） | 共有Reverbのノブを1回ドラッグ。20件の値を採取 | 705〜2,163 tickの19区間。0.965から0.275へ変化 |

Sonic 7で保存済みのReverbレーンを再生した場合は、レーンを記録待機にしていてもテイクが空になり、保存後のSegmentは元のバイト列と一致した。同じReverb.Mixを名前付きCCで操作するProjectでも、記録待機中のテイクは空だった。

HALion 7のSlot音量、実機でループをまたぐドラッグ、値が入ったテイクの取消しは受入が残る。追試ではいずれも対象の `performEdit` を採取できず、取消しはステータスバーの表示まで確認した。ループをまたぐテイクの分割はCTestで照合した。[追試ログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-knob-recording.sW61to/follow-up/loop-probe.log)

## 別起動からのWAV

通常の製品Releaseを別起動し、保存した3ケースを48 kHzステレオで全区間と範囲に書き出した。Sonic 7のS1 Volumeでは、対象パートの比較区間が1,738.74から1,569.22 LSB RMSへ変化し、PChannel 2の比較区間は対照とPCMが一致した。共有Reverbでは、Sonic 7の残響が451.37から188.12 LSB RMS、HALion 7が287.71から121.93 LSB RMSへ変化した。範囲WAVと全区間WAVの対応部分は3ケースとも最大差1 LSB。

Releaseの全CTest 161件が通過した。CTestでは同一tick、折り返しをまたぐドラッグ、後の操作と以前のカーブの重なり、段差の保存とUndoを照合した。実機での入力は検証アプリから行い、書き出しは通常の製品Releaseで行った。物理出力の録音と聴取は統合受入で扱う。[数値と照合結果](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-knob-recording.sW61to/verified.json) · [CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-knob-recording.sW61to/ctest.log) · [検証資料のチェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-knob-recording.sW61to/SHA256SUMS)
