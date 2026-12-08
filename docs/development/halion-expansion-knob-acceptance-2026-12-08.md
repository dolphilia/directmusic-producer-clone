# HALion 7／Sonic 7のSlot音量記録と折り返しの検証

2026-12-08。macOS 15.8.3 arm64、JUCE 9.0.5、HALion 7／HALion Sonic 7 VST3 7.5.10.1206。両製品のPChannel 1に `S1 Volume`（ParamID 2）のレーンを用意し、PChannel 2を対照とした。[ノブ記録の実装](halion-expansion-knob-recording-2026-12-08.md) · [連携拡張計画](../plans/macos-halion-integration-expansion-plan.md#13-パラメーター専用レーンとノブ操作の記録)

## 編集と保存

現在の製品コードに編集通知を記録する処理を加えた検証アプリを使い、実際のHALionエディターにポインター入力を送った。HALion 7はSlot RackのSlot 1にある青い音量バー、Sonic 7はSlot 1を選んだ状態で上部のオレンジ色の音量バーを使った。HALion 7の最初の試行ではMixerのフェーダーから対象の通知を採取できず、Slot Rackの操作で `S1 Volume` の通知を確認した。[Steinbergの標準オートメーション割り当て](https://www.steinberg.help/r/halion/7.5/en/halion/topics/automation/automation_parameters_r.html)

| 製品 | 単発変更 | ドラッグ | 6,144 tickで折り返す1回のドラッグ |
| --- | --- | --- | --- |
| HALion 7 | 770 tickで0.3082に変更 | 21件、0.6575→0.1438 | 折り返し前5件、後16件。19区間を保存 |
| Sonic 7 | 918 tickで0.9333に変更 | 21件、0.9417→0.1917 | 折り返し前5件、後15件。18区間を保存 |

折り返しでは、停止後に表示された既存カーブの置換範囲を確認して確定した。保存後のレーンにはループの前後に分かれた区間が入り、両者の間を結ぶカーブはなかった。両製品とも、21件の変更が入ったテイクを停止前に取り消した場合と、確定して保存したテイクを1回のUndoで戻した場合に、Segmentが操作前とバイト単位で一致した。

## 通常Releaseの別起動による再演奏

48 kHzの全区間WAVで、ドラッグ後のC4の対象周波数成分はHALion 7で306.20から8.23、Sonic 7で511.57から18.79に下がった。単発変更後はそれぞれ29.00、445.64だった。値は左チャンネルの3.31〜3.43秒にHann窓をかけた成分の大きさ。4,608 tickからの範囲WAVは、どちらも全区間WAVの対応サンプルと一致した。

4,608 tickからのCore Audio再生では、最初の対象音から変更後の値で鳴り、同じ周波数成分はHALion 7で7.37、Sonic 7で18.93だった。有限ループを含む別起動のCore Audio再生で、保存された折り返し後の低い音量を両製品で確認した。共有Reverbの影響を除いてPChannel 2だけを鳴らす対照では、レーンのある曲と対照曲のWAVが一致した。取消しとUndoの後は、両製品の全区間WAVが記録前の対照とサンプル単位で一致した。

HALion 7では、既存の `S1 Volume` レーンだけを再生した場合と、名前付きCCから `Reverb.Mix` を送った場合に、記録待機中でも編集通知が入らず、テイクは空だった。各Segmentは操作前とバイト単位で一致した。Sonic 7の同種の対照は前の検証に記録した。[Sonicの再生のみの対照](halion-expansion-knob-recording-2026-12-08.md#編集通知と保存)

共有 `Reverb.Mix` の単発変更では、両製品で1,475 tickの値0.45を段差として保存した。通常Releaseを別起動したWAVで、残響のRMSはHALion 7で287.71から186.97 LSB、Sonic 7で451.37から293.33 LSBに下がった。範囲WAVの対応サンプルとの差はそれぞれ0 LSB、最大1 LSBだった。

ReleaseのCTestは163件通過した。物理出力の録音と聴取は統合受入で扱う。[照合結果](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-knob-acceptance.TBAAa3il/verified.json) · [CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-knob-acceptance.TBAAa3il/ctest.log)
