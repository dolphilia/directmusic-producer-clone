# Wave項目の時刻欄とS3の統合照合

2026-11-12（日本時間）。macOS arm64のReleaseでGUI-05Cの時刻編集とS3を確認した。原版のWave／Loopページを参考に、Music TimeではBar／Beat／Grid／Tickの4欄を置き、Loopでは時刻とSamplesの両方から編集できるようにした。Clock Timeは時・分・秒と小数7桁で表示し、100 ns単位の値を保持する。Music Timeの位置は対象Track Groupsの拍子を使い、LengthとOffsetの欄は0から数える。符号付きTickは近いグリッドからの差を表す。音楽位置で編集する素材内の時刻は、Segment先頭を起点にTempoを用いて換算する。未編集の欄は元の100 ns値またはサンプル番号を使う。[原版のWaveページとLoopページ](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track.md#timeline-上の-wave-項目の-properties) · [DirectMusic SDKのWave項目ヘッダー](https://documentation.help/DirectMusic/dmusiowaveitemheader.htm)

## ひとつのProjectで行った操作

1. 6/8・5グリッドのSegmentに音符、埋め込みBand0、空のClock TimeとMusic TimeのWave Trackを用意した。Releaseで空のDLS Collectionを作り、Tone.wavを取り込み、Instrumentを追加した。Regionの鍵域は60〜64、ループは開始80・長さ160 samples。Band0のPChannel 1へ割り当てた。[入力の生成](../../local/evidence/gui05c-wave-time/fixture.cpp)
2. DLSから独立したTone.wvpを作り、ファイル行をClock Time、子ノードをMusic Timeのトラックへドラッグした。Clock TimeではStartを0.5000123秒、Offset Byを0.0000001秒に設定。Loopの時刻入力で80〜229 samplesを作り、Lengthを固定してSamplesのStartを90へ移動した。Wave参照先を8 kHzのToneから16 kHzのAlternateへ変更しても90〜239 samplesを保ち、時刻欄は開始0.0056250秒、終了0.0149375秒、長さ0.0093750秒に更新された。
3. Music TimeではStartを `1:5:2:-5`、Offset Byを `0:0:0:1`、Belongs Toを `1:5:1:0` にした。LoopのStart Tickに17を入力すると89 samplesになった。SamplesでStartを91、Endを240に設定し、150 samplesで保存した。
4. Projectを別起動し、両時間方式のWaveタブとLoopタブを開いた。Clock Timeで秒に60を入力すると適用を拒否した。警告後、両項目を編集せずApplyし、Projectを再保存した。Music TimeのLoop Startは17 ticksの表示と91 samplesを維持し、SGP、DLP、PROと素材3ファイルのSHA-256は再保存前と全て一致した。[別起動したTimeline](../../local/evidence/gui05c-wave-time/01-restored.png) · [再保存前のSHA-256](../../local/evidence/gui05c-wave-time/saved.sha256)

## 保存値と再演奏

| Wave配置 | 保存値 | 48 kHzでの発音区間（開始を含み、終了を除く） |
| --- | --- | --- |
| Clock Time | 開始5,000,123、長さ1,000,000、Offset 1（100 ns単位）。ループ90〜239。参照先Alternate | 24,001〜28,801 frames |
| Music Time | 開始1,607、長さ154、Belongs To 1,536 ticks。Offset 6,510（100 ns単位）。ループ91〜240。参照先Tone | 50,219〜55,031 frames |

別起動後のCore Audio callbackはDLS 15,719 frames、Wave 9,612 framesで、自然終了時のエラーは空だった。DLSのpool PCMと独立Wave、BandとWave項目の参照GUIDを独立に検査した。範囲WAVの96,000 framesを素材PCM、ループ、OffsetとDLSのエンベロープから計算し、左右のint16誤差は0だった。[独立照合のスクリプト](../../local/evidence/gui05c-wave-time/verify.py) · [照合結果](../../local/evidence/gui05c-wave-time/verified.json) · [実機のcallback](../../local/evidence/gui05c-wave-time/reopened-live.json)

Debug／Release CTestは各137件、core ASan／UBSanは136件成功。原版の欄構成をJUCEのテキスト入力で再構成した。Clock Timeの書式と、素材内の音楽時刻をSegment先頭から換算する規則はMac側の判断（I）。音響録音・聴取は未実施。GUI-05CのS3を受け入れ、R7の統合回帰に含める。[GUI-05の比較順](../plans/original-gui-fidelity-plan.md#専用エディターと統合の比較順)
