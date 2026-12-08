# HALionのパラメーター専用レーンの実装と照合

2026-12-08。macOS 15.8.3 arm64、JUCE 9.0.5、HALion 7／HALion Sonic 7 VST3 7.5.10.1206。基準は `4421fc95` に連携拡張の作業差分を載せたmacOS Release。[連携拡張計画](../plans/macos-halion-integration-expansion-plan.md)

## 選択、保存と配送

HALionオートメーション画面で公開パラメーターを選択し、**Add Parameter Lane** で現在のSegmentにParameter Controlレーンを追加する。保存先はSegmentの `prmt`。VST3のクラス、ParamID、PChannelと公開名、音楽時刻、0〜1の値とカーブ形状を保持する。再生側は公開名とIDの組を照合し、同じIDが別の名前で公開された場合は配送を止める。既存の名前付きCCとSMFの経路も利用できる。[操作画面](../../apps/desktop/src/appearance/HalionAutomationWindow_mac.mm) · [保存形式](../../modules/formats/src/param_control.cpp) · [ラックの照合と配送](../../apps/desktop/src/playback/PluginRack.cpp)

レンダー計画はカーブを時刻付きの点に展開し、開始位置と折り返しでその時点の値を復元する。点はJUCEのVST3ホストを介して `inputParameterChanges` へ送る。段差を含む点のサンプルオフセットと7ビットCCでは表せない値の精度、旧名の配送拒否を自動試験で確認した。[レンダー](../../modules/engine/src/renderer.cpp) · [ホストの変更](../../cmake/patches/juce-vst3-midi-ports.patch) · [共有ラック試験](../../tests/plugin_rack_tests.cpp) · [VST3の点と補間](https://steinbergmedia.github.io/vst3_doc/vstinterfaces/classSteinberg_1_1Vst_1_1IParamValueQueue.html)

## 実機のWAVとCore Audio

製品の画面を組み込んだ検証用アプリで **Add Parameter Lane** を実行し、既存のTimeline編集処理から点とカーブを入力した。保存したProjectに名前付きCCルートがないこと、Segmentのレーン名とID、カーブ時刻と値を独立したスクリプトで照合した。書き出しは通常Releaseを別起動して実行した。いずれのProjectも全区間のWAVは48 kHzステレオ、384,000フレーム。

| 製品と公開パラメーター | 保存した操作 | 波形の比較 |
| --- | --- | --- |
| Sonic 7　S1 Volume（ID 2） | 4,800〜5,160 tickで1から0の直線 | 保持音の終盤のRMSが対照の1,688.86 LSBから0.31 LSBへ下がった。PChannel 2の比較区間は対照とPCMが一致した |
| Sonic 7　Reverb.Mix（ID 303169536） | 曲頭は0、4,224 tickで1 | 前半の残響は0.45 LSB RMS、初期Mixを維持した対照は559.23 LSB RMS。後半の残響は451.37 LSB RMS |
| HALion 7　Reverb.Mix（ID 303169537） | 曲頭は0、4,224 tickで1 | 前半の残響は0.03 LSB RMS、対照は106.74 LSB RMS。後半の残響は287.71 LSB RMS |

Reverbの途中書き出しは両製品とも4,416 tickから246,000フレーム。全区間WAVの対応部分との差は最大1 LSBだった。Sonicの音量は4,950 tickから229,312フレームを書き出した。最初の比較区間のRMSは291.77 LSB、全区間WAVの同じ時刻では291.68 LSB。後続のPChannel 2はPCMが一致した。

SonicのReverbを通常Releaseの48 kHz Core Audio callbackで再生し、0〜6,912 tickの折り返しを確認した。初回と2回目の前半の残響ピークはそれぞれ0.00018、0.00027。後半は0.04244、0.04346だった。[WAVとcallbackの測定値](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-parameter-lanes.YCocKZ/verified.json)

当時のReleaseは全CTest 161件を通過した。この時点で実機の画面操作から確認したのはレーン作成で、ノブ操作の記録は後続で照合した。[CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-parameter-lanes.YCocKZ/ctest-release.log) · [検証資料のチェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-parameter-lanes.YCocKZ/SHA256SUMS) · [ノブ操作の記録](halion-expansion-knob-recording-2026-12-08.md)

## 最新Releaseで専用レーンにカーブを描く

HALion Sonic 7の **S1 Volume** とHALion 7の **Reverb.Mix** を通常Releaseで開き、各レーンの **カーブを描く** で0〜1,152 tickの直線を追加した。Projectを保存し、Segment内ではSonic 7の値が0.056→0.417、HALion 7の値が1.000→0.639だった。いずれも編集前と編集後のProjectを同じReleaseから別々に開き、48 kHzステレオで書き出した。

Sonic 7は最初の音の0.16〜0.30秒でRMSが1,995から58 LSBに下がった。HALion 7は0.65〜1.00秒の残響が0.026から90.4 LSB RMSになった。両製品の後半の対照区間は編集前後でサンプル単位で一致した。Releaseの全CTest 166件が通過した。[保存値とWAVの比較](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-lane-draw.pWLIK5iQ/verified.json) · [CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-lane-draw.pWLIK5iQ/ctest-release.log) · [記録のチェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-lane-draw.pWLIK5iQ/SHA256SUMS)
