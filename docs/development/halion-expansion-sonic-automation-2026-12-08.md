# Sonic 7の名前付きパラメーターと共有Reverbの受入

2026-12-08。macOS 15.8.3 arm64、JUCE 9.0.5、HALion Sonic 7 VST3 7.5.10.1206。標準音源1台の工場GM Modeで、同じCC102をSlotの音量に使うProjectと共有AUXのMixに使うProjectを照合した。[連携拡張計画](../plans/macos-halion-integration-expansion-plan.md)

## 保存とルーティング

Sonic 7の標準音源でも、公開パラメーターの検索・選択、CC102〜119の登録、Projectのルート検証、VST3のメタデータ更新監視を使う。CCを受けるPChannel、公開名、VST3 ParamIDを保存する。プラグインがメタデータ変更を通知すると一時的に旧対象への配送を止め、メッセージスレッドで現在の名前とIDを照合する。HALion 7とSonic 7それぞれの保存とID再利用を既存の共有ラック試験に加えた。[画面と保存](../../apps/desktop/src/appearance/PluginInstruments.cpp) · [ルーティング](../../apps/desktop/src/playback/PluginRack.cpp) · [共有ラック試験](../../tests/plugin_rack_tests.cpp)

## Sonic 7のSlot音量

製品のダイアログを組み込んだ検証用アプリで **S1 Volume** を選び、PChannel 1のCC102とSequenceレーンを保存した。保存されたParamIDは **2**。通常の製品Releaseを別起動し、全区間と途中からのWAVを書き出した。曲の後半でPChannel 1のCC102を127から0に下げると、同じノートのRMSは対照の **1,738.74 LSB** から **0 LSB** に下がった。後続のPChannel 2は両方とも **2,511.49 LSB RMS** で、対象区間のPCMが一致した。4,608 tickからの240,000フレームは全区間WAVの対応部分と一致した。

## Sonic 7の共有AUX

工場GM Modeで **Effects → AUX FX 1 → Reverb** を開き、Mixの **Assign to New Automation** でGlobalの **Reverb.Mix** を公開した。この状態をSonicのMultiとして取得し、Producerの一覧で選択してPChannel 1のCC102に登録した。保存されたParamIDは **303169536**。PChannel 1のSendはCC91で127、PChannel 2は0に固定した。[Sonicのオートメーション設定](https://www.steinberg.help/r/halion-sonic/7.5/ja/halion/topics/automation/automation_setting_up_c.html?contentId=N5~XoH5HHgm31DVcaihZFQ) · [MIDIと共有AUX](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/midi_editing_and_controllers/midi_controllers_and_aux_fx_c.html)

通常の製品Releaseで別起動し、CC102でMixを0にした前半の残響は **2.77 LSB RMS**、初期のMixを保った対照は **566.53 LSB RMS**。CC102を127に上げた後半は **451.37 LSB RMS** だった。4,416 tickからの246,000フレームと全区間WAVの対応部分の最大差は **1 LSB**。同じParamIDに旧名を記録した対照Projectは、名前が一致しないと表示され、書き出しを中止した。

通常Releaseの48 kHz Core Audio callbackでも、4,416 tickからの途中再生を確認した。0〜6,912 tickを1回繰り返すProjectでは、初回と折り返し後の両方で、前半の残響ピークは **0.001未満**、後半は **0.04以上** だった。折り返すたびにMixの0と127が再び適用された。

## HALion 7のポートB回帰

同じReleaseで、既存のポートA／B比較曲を書き出した。切替後のPChannel 1を左へ振ると右の基音は **0.075 LSB**、右へ振ると右の基音は **1,396.50 LSB**。Expressionを下げた区間の左の基音は対象パートで **1,141.89 → 156.84 LSB**、対照のPChannel 16は **94.05 → 94.25 LSB** だった。[ポートBの比較値](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-sonic-automation.3IEYk4/picker/port-b-metrics.txt)

Releaseの全CTest 161件が通過した。検証用アプリでの入力操作、通常Releaseの書き出し、Core Audio、回帰試験を区別して記録した。物理出力の録音と聴取は後続の統合受入に含める。[Global Automationの画面](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-sonic-automation.3IEYk4/editor/published.png) · [測定結果](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-sonic-automation.3IEYk4/verified.json) · [検証資料のチェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-sonic-automation.3IEYk4/SHA256SUMS)
