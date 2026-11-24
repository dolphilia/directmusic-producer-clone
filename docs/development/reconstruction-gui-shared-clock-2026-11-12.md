# GUI-04B Secondaryの共有時計

2026-11-12（日本時間）。手動のSecondary枠とMotif試聴で、Primary演奏中のMusic Timeを有効テンポに追従させた。原版のSDKでは、演奏のテンポがMusic TimeとClock Timeの換算と境界の解決を決める。Control Secondaryに不足する制御データはPrimaryで補い、Primaryに専用のTime Signature Trackがある場合はその拍子を使う。[Microsoft DirectX 9 SDKのテンポ仕様](https://documentation.help/DirectMusic/changingthetempo.htm) · [Control Segmentの仕様](https://documentation.help/DirectMusic/controlsegments.htm)

## 実装した境界とMacでの選択

- 演奏エンジンが有効テンポとGrid・Beat・Bar・Play Marker・Segment Endをサンプルごとに渡す。手動枠は自分のSegmentのStartとテンポマップを保持する。Primaryが動いている間はその有効テンポでMusic Timeを進め、Primaryのみが止まると位相を保ったまま自分のテンポに戻る。Clock Timeの枠は自身の時間間隔で進む。
- QueueでPrimaryが交代した場合、Segment Endの要求は交代点で実行し、Beat／Barの要求は交代後の演奏に沿って処理する。Alignは交代、ループや共有拍子の切替で開始点を再計算する。自然終了で次のPrimaryがない場合は従来どおり拍・小節の待機を終端で解決し、Play MarkerやAlignの未成立は取り消す。
- Primaryのみの境界Stopで時計がなくなる場合は、そのサンプルからSecondaryの待機中の停止を自身の時計で解決する。全体Stopは同じサンプルで枠と予約も止める。独立した枠の演奏・停止に関する細部は、原版撮影で確認できた範囲を基に決めたMac側の規則。[原版の境界停止の撮影](../../legacy/windows/docs/analysis/original-gui/seg-12-loop-boundary.md) · [Secondaryの原版Helpと観測範囲](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export.md#primary-と-secondary)

## Releaseでの確認

合成Project `Shared Clock.pro` に、左に定位するPrimaryのパルスと右に定位する手動Secondaryを用意した。Releaseを起動してProjectを開き、Secondary枠の開始境界をSegmentの保存済みBeatに設定した。Primaryを60 BPM・4/4で開始し、Secondaryが第2拍に入った。15秒で文書内のControl Secondaryが90 BPM・3/8を引き継ぎ、23秒で60 BPM・4/4に復帰した。26秒でPrimaryのTempoイベントにより150 BPMへ移った。画面で90 BPM、Control Secondaryの表示、150 BPMを確認し、4/4への復帰時点はSMFとPCMで照合した。

CtrlクリックでPrimaryだけを26.506667秒で停止した。Secondaryはその時点の位相を保持して自身の120 BPMで続き、停止後の最初の発音は26.873333秒だった。Secondary枠の境界Stopで演奏MIDIが確定し、WAVは手動で確定した。

| 検査 | 結果 |
| --- | --- |
| 48 kHz Core Audio callbackと演奏WAV | Primary 32音、Secondary 45音。SMFのTempoを積分して換算した全発音・消音位置と最大1サンプル差 |
| SMF1／768 PPQ | 60→90→60→150→120 BPM。拍子は4/4→3/8→4/4。各枠のNote On／Offを独立読取 |
| 別プロセスの範囲WAV | 同じ保存済みProjectから10,752〜23,808 tickを出力。595,200フレームが演奏WAVのPrimary成分と16-bit PCMで一致 |
| 入力保持 | Projectと3本のSGP、DLPが試験前のSHA-256と一致 |

合成入力の生成コード、独立照合スクリプト、Core Audioの診断、収録物は `local/evidence/gui04-shared-clock/` にある。OSの保存パネルが選択していた前回の試験ディレクトリに収録した `Performance.wav` と `Performance.mid` は今回の証拠ディレクトリにも複製した。

## 回帰と次の受入

Debug／ReleaseのCTest各135件、core ASan／UBSan 134件、対象のcore TSan 4件が成功した。追加した `transport_shared_clock` は、Control開始・終了とPrimaryのTempo変更、固定Clock Time、拍子変更前に予約したBeat開始／Bar停止、Queueの非境界StartとAlign、PrimaryのみのGrid停止後の位相を8 kHzのPCM・MIDI時刻で確認する。callback内の確保・解放は0件だった。[回帰試験](../../tests/transport_tests.cpp)

手動Primary切替で旧計画に属する入れ子のSecondaryとStyleの保持・再生成、およびそれらを含む同じProjectでのS2統合が残る。変更後のBeat／Barの予約は今回のエンジン試験で確認し、Releaseの操作列と仮想Core MIDIによる切替時のNote Off／CCはS2で照合する。音響録音・聴取と物理MIDI実機も継続項目。[GUI-04Bの受入](../plans/original-gui-fidelity-plan.md#gui-04の区切り)
