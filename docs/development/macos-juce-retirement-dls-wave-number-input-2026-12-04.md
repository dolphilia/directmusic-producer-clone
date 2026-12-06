# DLS RegionとWaveの数値入力

DLS RegionのPhase Group ID、Root Note、ループ開始と長さの4欄と、DLSプール内Wave・独立WaveのSampleの9欄を標準構成でAppKitへ直接接続した。音名の解釈、入力範囲とステップ、反復・選択範囲の整合、元の編集コマンドを引き継いだ。標準の両フォームから旧 `PropertyNumberEditor` の生成参照が外れた。[実装](../../apps/desktop/src/editors/ProducerProperties.cpp) · [生成参照](../../local/juce-retirement-dec01/appkit-dls-wave-number-input-signed.nNlOoh/linkage/dls-wave-number-symbols.json)

署名済みarm64展開候補 `bf109ceb63d64cc860318391fc45e78bde543d452d1e4f9e50e1c9bf751fb07c` と先行候補を照合した。候補ZIPは `cc9fc3ae7676d2c07fd5d39a87d61e210d95325093673acc55f276c39c34f7cf`。標準160件と比較159件のCTestが通過した。[展開候補とログ](../../local/juce-retirement-dec01/appkit-dls-wave-number-input-signed.nNlOoh/) · [外付け保管台帳](../../local/external-storage/juce-retirement-dls-wave-number-input-2026-12-04.tsv)

| 対象 | 設定を保存して別起動で復元 | 先行と全バイト一致した保存ファイル | 48 kHzのCore Audioで最初の再生を確認した信号 |
| --- | --- | --- | --- |
| DLS RegionのWave LinkとOverride | 日英。位相グループ25、MasterとMultichannel、右チャンネル、減衰12.30 dB・Fine Tune −7.25半音・D5 | `09b646b7…` DLP | DLS 18,064フレーム |
| DLS RegionのSample Playback | 日本語。継承時の無効欄、開始501・長さ1,200、Loop and Release | `7e99d989…` DLP | DLS 16,528フレーム |
| DLSプール内のToneのSample | 日本語。ループ開始125・長さ2,399 | `5c16fb2d…` DLP | DLS 17,552フレーム |
| 独立WaveのStereoのSample | 日本語。ループ開始1,325・長さ3,301、選択長のロック | `c27732e7…` WVP | Wave 5,839フレーム |

取消しとUndo／Redoを確認し、Sampleでは初回と同じ表示器での倍率変更からの復旧も照合した。独立RIFF検査でWave Linkは `wlnk` とリージョンの `wsmp`、Sample Playbackは `prlp` 追加とリージョンの `wsmp`、残る2例は対象Waveの `wsmp` に差が限られた。各192,000フレームの範囲WAVは対応する先行候補と全バイト一致し、4例とも別起動の再演奏と両回のStop後の無音を確認した。[操作資料](../../local/juce-retirement-dec01/appkit-dls-wave-number-input-proof.cRqxSS/) · [RegionのRIFF検査](../../local/juce-retirement-dec01/appkit-dls-wave-number-input-proof.cRqxSS/accepted-region-riff.json) · [WaveのRIFF検査](../../local/juce-retirement-dec01/appkit-dls-wave-number-input-proof.cRqxSS/sample/accepted-sample-riff.jsonl) · [WAVと実機コールバック](../../local/juce-retirement-dec01/appkit-dls-wave-number-input-proof.cRqxSS/audio/)
