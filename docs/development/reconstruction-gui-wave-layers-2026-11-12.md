# Wave TrackのPart・Layer・Variationの照合

2026-11-12（日本時間）。GUI-05Cのうち、Wave Trackの展開・折りたたみ、2段のVariation、Layerの挿入と配置をmacOS arm64 Releaseで確認した。見た目と操作の根拠はDirectMusic Producer 5.3.0.900の同梱Help。合成ProjectはClock TimeのWave Track、ChimeとPulseの8 kHz・16-bit mono各8,000 framesを持つ。Macの実機画面は1280×828 pt・Retina 2倍・通常2段表示、比較用の保存画像はアプリの内容領域1280×800 ptを1倍で採取した。[原版のWave Track調査](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track.md) · [展開と折りたたみの原版図](../../legacy/windows/docs/analysis/original-gui/figures/wave-help-01-parts-and-items.gif) · [合成入力の生成](../../local/evidence/gui05c-wave-track/fixture.cpp)

## 保存と画面操作

Partを展開すると、1〜32のVariationを2段に並べ、下に文字付きLayerと無名の追加行を表示する。Partで利用できるVariationだけを操作できる。選んだ番号を項目の表示と新規配置のマスクに使い、Transportの試聴・書き出しのVariation選択は従来のTransport設定で指定する。展開状態・表示マスク・Layerの縦位置は文書ごとのMac View設定に保存する。プロジェクトにあるWaveの名前とPCMのピークを配置に描き、選択中は赤で表示する。

公開SDKのWave項目ヘッダーにはLayer用のフィールドがない。Macの編集情報 `qWLd` にGUID、版1、Layer数または各項目のLayer番号を格納した。既存の `waih`、`DMRF`、PartヘッダーにはLayerを書き込まない。対応する編集情報を持たない旧項目はLayer `a` に表示し、未知の版は保持する。原版の編集用Layer情報との往復互換は未確認。[DirectMusic SDKのWave項目ヘッダー](https://documentation.help/DirectMusic/dmusiowaveitemheader.htm) · [保存形式とLayerの回帰試験](../../tests/wave_playback_tests.cpp)

ReleaseでPChannel 1のPartを展開し、Variation 1だけを外した。無名行を右クリックして `Insert Wave...` を選ぶと、参照が `Empty` の間はInsertが無効だった。Cancelで項目は増えなかった。再度開き、Pulseを第1小節の第3拍に配置するとLayer `b` が付き、下に空行が増えた。Layer `b` の上へ空Layerを挿入するとPulseは `c` へ移った。Variation 1を再表示してChimeを `a` から `b` に縦ドラッグした。`Add Wave Part(s)...` で既定候補のPChannel 2を追加した。

保存後の別起動で、PChannel 1の展開、Variation 1がOff・2がOn、PChannel 2の折りたたみを確認した。絞り込んだ状態のSelect AllではPulseだけが対象になった。Variation 1を再表示するとChimeは `b`、選択中のPulseは `c` にあり、波形と名前を確認できた。[別起動で復元した表示マスク](../../local/evidence/gui05c-wave-track/02-restored-filter.png)

## 独立照合

SGPを独立に読み、PartのPChannelが保存値0・1、Layer数3、ChimeがLayer 1、PulseがLayer 2（いずれも0起点）であることを確認した。Chimeの `waih` と参照は移動前と同じだった。PulseのVariationマスクは `0x00000002`、開始と長さは各10,000,000（100 ns単位）。新しいPChannel 2のPartは空だった。[RIFFとWAVの独立検査](../../local/evidence/gui05c-wave-track/verify.py) · [検査結果](../../local/evidence/gui05c-wave-track/verified.json)

Variation 1のWAVはLayer編集の前後で各192,000 framesが全バイト一致した。Variation 2を指定して別に書き出すとPulseがframe 48,000から48,000 frames鳴った。両WAVを8 kHzの元PCMから独立に補間し、全フレームのint16最大誤差はVariation 1が1、Variation 2が0。別起動後、表示をVariation 2だけにした状態で通常のTransportを先頭から再生し、Core Audio callbackでWave 48,000 framesと自然終了を確認した。[Variation 1の別起動後WAV](../../local/evidence/gui05c-wave-track/after.wav) · [Variation 2のWAV](../../local/evidence/gui05c-wave-track/variation-2.wav) · [callbackの結果](../../local/evidence/gui05c-wave-track/after-replay.json)

Debug／Release CTest各137件、core ASan／UBSan 136件成功。GUI-05CではWave項目のWave／Loop／Performance／Variationsの4タブ、Source欄とEnd／Lengthのロック、Treeからのドラッグ配置、欠落した配置のOpen Waveが残る。物理的な録音・聴取は未実施。[GUI-05Cの計画](../plans/original-gui-fidelity-plan.md#専用エディターと統合の比較順)
