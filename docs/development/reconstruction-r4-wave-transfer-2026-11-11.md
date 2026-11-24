# R4：WaveとDLSの相互変換、波形の拡大とループ設定（2026-11-11）

DLSのWave poolとProject所有のWave文書を相互にコピーできるようにした。旧Windowsの実装にはDLSへのPCM追加と独立Waveの所有・保存がある（L）。Mac版の両方向の操作と新規IDの扱いは再構築の判断（I）。DLSでは音源データとInstrumentが別の構造を持つ（D）。[旧DLS実装](../../legacy/windows/src/producer/dls.cpp#L270)、[旧Wave文書の契約](../../legacy/windows/docs/analysis/wave-document-contract.md)、[MicrosoftのDLS資料](https://learn.microsoft.com/en-us/windows-hardware/drivers/audio/dls-download-support)

## WaveとDLSの間でコピーする

- DLS窓のAdd Project Waveで、Project内のWaveを選択する。未保存の編集を含む現在のWaveをpoolに追加し、追加したWaveを選択する。Import WaveはWAV／WVPファイルから同じ追加処理を使う。
- 追加はDLS文書の1回のUndo／Redo。新しいpool cueを末尾に加え、既存cueの番号・別名、InstrumentとRegionの参照を維持する。追加したWaveを楽器で使う場合はAdd InstrumentまたはRegionのWave欄で割り当てる。
- DLS窓でWaveを選び、Create Wave Documentを押すと、新しいProject所有Waveが開く。既定名はWaveの名前。元のWaveと同名なら、Project保存時に別のファイル名を割り当てる。コピーのサンプル設定にはpool Waveの既定値を使う。
- PCMとformat、WSMP、SMPL、未知chunk・paddingをコピーする。新しいGUID／DLS IDを割り当て、埋込DLS IDに拡張bytesがある場合は保持する。表示に使えるUnicode名がない場合は、既存INFOを保持しながら、変換できる名前、ファイル名またはWave番号から補助名を作る。

現在のPCM検証は8／16-bit。ステレオの左右データは往復で保持する。DLS内蔵音源のRegion発音は既存のmono mixを使う。WSMPの対応は1ループまで。SMPLは独立メタデータとして保持し、WSMPへの自動変換は行わない。

## Wave波形の表示とループ

Wave文書の＋／−で表示フレーム数を半分／2倍にし、水平スクロールで位置を移動する。Fitで全体を表示する。開いている各Wave窓が表示範囲を持ち、同じ窓に戻ると保持する。開き直しは全体表示。挿入位置が表示内にあればその位置を基準に拡大し、表示外なら中央を使う。拡大時も選択・挿入・書き出しの座標はWave先頭からの絶対フレーム。旧版Helpの拡大／スクロールの記録を参照した（L/I）。[旧Wave表示の検証](../../legacy/windows/docs/analysis/ui-wave-viewport-2026-10-09.md)

WaveのSample / Loopページまたは波形の右クリックメニューからSet Loop From Selectionを使う。緑がWSMPの開始、青が排他的終了を示す。Clear Sample LoopはWSMPを解除する。どちらも1回の履歴に記録し、PCM・SMPLを保持する。Zoom、スクロール、Fitは文書に保存しない。Snap to Zero、Clone Loop、Find Best Loop Endは後続。[旧ループ編集の記録](../../legacy/windows/docs/analysis/ui-wave-loop-tools-2026-10-09.md)

## 検証

- Debug／Release CTest各71件、core ASan／UBSan 70件。追加した`dls_wave_transfer`でステレオの往復、WSMP／SMPL、拡張ID・padding、pool cueの別名、元のRegion、Undo／Redo、異常なループの拒否を検証した。`wave_pcm_splice`でも選択からのWSMP更新／解除がSMPLやPCMを変更しないことを検査した。
- Apple M1 Pro、macOS 15.6.1。Release GUIで表示範囲0〜48,000を0〜24,000へ拡大し、12,000〜36,000へスクロール。拡大画面の中央付近で24,024〜24,025を選択できた。別の窓から戻ると範囲が維持され、Fitで全体に戻った。
- 14,000〜19,000の選択をループに設定してから、未保存のWaveをProject内からDLSへ追加した。元Waveのループ編集をUndoし、追加したDLS Waveから独立したWVPを作成した。48 kHz・16-bitのステレオWVPもファイルからDLSへ追加し、再び独立したWVPとして保存した。
- 別のRIFFパーサーで、mono 96,000 bytes、stereo 192,000 bytesのPCMが入力と一致し、既存Region・Wave・Segment、pool cueとProject内5文書の参照を保持することを確認した。元のmono Waveのループは開始12,000・長さ9,000、新しいWaveでは開始14,000・長さ5,000。
- Releaseの別起動で両方の新しいWVPを試聴し、保存したProjectで既存DLSとWaveの同時再生を確認した。48 kHzのCore Audio callbackで試聴・停止後のpeak 0・再開を検査した。音響録音・聴取および原版の新たな動的比較は未実施。

作業コピー、`audit.py`、`independent-audit.json`、試聴と再読込のログは`local/evidence/r4-wave-transfer/`に保存した。
