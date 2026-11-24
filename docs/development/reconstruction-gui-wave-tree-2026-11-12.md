# Project TreeからのWave配置と参照先の変更

2026-11-12（日本時間）。macOS arm64のReleaseでGUI-05CのTreeからの配置、参照先の変更、保存と別起動を確認した。操作の根拠はDirectMusic Producer 5.3.0.900の同梱Help（D）。合成Projectは空のWave Partを2つ持つClock TimeのSegment、Chime（8 kHz・8,000 samples）、Pulse（16 kHz・8,000 samples）、Short（16 kHz・32 samples）を用いた。[Wave Trackの挿入手順](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track.md#trackpartlayer-の表示と操作) · [検証素材の生成](../../local/evidence/gui05c-wave-tree/fixture.cpp)

## ドロップ位置と保存

| Project Treeでの操作 | Releaseで確認した結果 |
| --- | --- |
| Chime.wvpのファイル行をTimeSigへドロップ | Wave配置と文書の変更なし |
| Chime.wvpのファイル行をPChannel 1のLayer `a` へドロップ | 第1小節第2拍（0.500秒）、長さ1秒、Variation 1。Undo／Redoで削除と復元 |
| Variationを全てオフにして無名行へドロップ | 保存後もChime 1件のみで、Layer数は1 |
| Pulseの子ノードをPChannel 1の無名行へドロップ | 第1小節第3拍（1.000秒）、長さ0.5秒、Variation 2。行がLayer `b` になり、次の無名行を表示 |
| Chime.wvpを折りたたんだPChannel 2へドロップ | 第2小節先頭（2.000秒）、Layer `a`、長さ1秒、Variation 1 |

有効な移動先にはLayerと開始位置のガイドを描画する。確定位置はTimelineのSnapを使う。ドロップとLayer追加は1回の履歴に入り、保存後の別起動で3件の位置、Layer、Partと名前を確認した。DLS内のWaveは従来のWave文書への変換から配置できる。[別起動の画面](../../local/evidence/gui05c-wave-tree/01-restored.png)

## Wave参照の変更

第1小節第2拍の配置を選び、Waveタブの参照欄でPulseを選ぶと、Source lengthは1,000 msから500 msに切り替わった。Revert PlacementでChimeに戻した。Offset Byを10 msに設定した状態でShortを選ぶと、OffsetがPCM範囲外になるためApplyを拒否した。警告後に保存したSGPは直前と全バイト一致した。

同じ配置をPulseに変更するとOffsetの表示は80から160 samplesになった。Start、Length、Offsetの保存値、LayerとVariationは同じだった。UndoでChime、RedoでPulseに切り替わり、Projectの別起動後に `Open Wave` でPulse.wvpの波形を開けた。変更対象のSGPはWaveの参照GUIDの16バイトだけが変わり、元のWave 3ファイルのSHA-256は一致した。ファイル名付きの旧参照では、参照先の変更時に旧記述子の一致条件を無効にし、未知チャンクと既知ヘッダーの拡張を保持することを回帰試験で確認した。[DirectMusic SDKのオブジェクト記述子](https://documentation.help/DirectMusic/dmusobjectdesc.htm) · [形式の回帰試験](../../tests/wave_playback_tests.cpp)

## WAVとCore Audioの照合

| 保存版 | PChannel 1の48 kHz出力区間（開始を含み、終了を除く） | PChannel 2 |
| --- | --- | --- |
| 参照変更前 | Chime、24,000〜71,520 frames | Chime、96,000〜144,000 frames |
| 参照変更後 | Pulse、24,000〜47,521 frames | 同じ |
| Part 1をVariation 2に限定した比較用コピー | Pulse、48,000〜72,000 frames | 同じ |

3本の各192,000 framesを元PCMから独立計算した。参照変更後は素材の終端で理論位置より1 frame長く最後のサンプルを出力した。該当する1 frameを含め、左右の最大int16誤差は1。別起動の実Core Audio callbackではWave 71,521 frames、自然終了、エラーなしを確認した。音響録音・聴取は未実施。[独立照合](../../local/evidence/gui05c-wave-tree/verify.py) · [照合結果](../../local/evidence/gui05c-wave-tree/verified.json) · [実機のcallback](../../local/evidence/gui05c-wave-tree/reopened-live.json)

Debug／Release CTestは各137件、core ASan／UBSanは136件成功。GUI-05Cの残りはWave項目のBar／Beat／Grid／Tick、Clock Timeの表示とLoop時刻欄を原版Helpと照合し、S3を通すこと。[残作業](../plans/original-gui-fidelity-plan.md#gui-05cの次の区切りwave項目と参照配置)
