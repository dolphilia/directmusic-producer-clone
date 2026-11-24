# R4：WaveとDLSのPCM切り取り・貼り付け（2026-11-11）

Wave文書とDLS内のWaveに、PCM EditページからCut／Copy／Paste／Deleteを接続した。旧版の資料は、Copyで波形を変更せず、Cutで削除した範囲を詰め、Pasteで指定位置へ挿入する操作を記録している。PCMの選択は開始フレームを含み、終了フレームを含まない。挿入位置は選択範囲と別に指定できる。既存ループ端の挿入規則は旧Windowsの再構築実装を参照した（L）。[旧PCM編集記録](../../legacy/windows/docs/analysis/q3-wave-pcm-2026-10-07.md)、[旧PCM編集実装](../../legacy/windows/src/producer/wave_pcm.cpp)

## 操作と文書への反映

- 波形をdragするかSelection start／endへフレームを入力する。ドラッグの開始点はInsert atにも入る。範囲と挿入欄のEnterでは編集を実行しない。Trim to Rangeは選択部分を残す。
- PCM Editのボタン、Editメニュー、ショートカットでCut／Copy／Paste／Deleteを操作する。CutとDeleteは選択を詰め、PasteはInsert atから挿入する。Copyで保存状態と履歴は変わらない。Cut／Delete／Pasteは各1回のUndo／Redoで戻せる。
- アプリ内clipboardは8／16-bit PCMを元のチャンネル順と整数値で保持する。sample rate・チャンネル数・bit depthが一致すればWave文書とDLS Waveの間でも貼れる。PCMのclipboardには参照・ループ・文書IDを含めない。
- キュー、範囲ラベル、WSMP／SMPL loop、factのフレーム数を更新する。挿入がループ開始点ならループ全体が後ろへ移り、ループ内なら伸び、排他的終了点への挿入はループを伸ばさない。削除で空になったループは外す。未知chunk、拡張record、残存するpaddingと文書IDは保持する。
- DLS内では同じWaveを使う明示的なRegion loopも補正し、継承Regionは継承のまま維持する。pool tableのoffsetを更新して後続Waveを参照できるようにする。全フレームを削除したDLS Waveを使うRegionは無音になり、再度貼り付けられる。
- Segment上のWaveイベントは独立した配置。既存のsource offset／loopの値を保持し、編集後のWaveでその参照が範囲外になる場合は編集全体を拒否する。playlist順序、Broadcast Waveの時刻参照、再生成が必要なpeak情報を持つ構造編集も拒否する。

## 検証

- Debug／Release CTest各70件、core ASan／UBSan 69件が成功。追加した`wave_pcm_splice`はstereo interleave、8-bit odd padding、ループ両端と中央、cue／ltxt、全範囲削除後の貼り付け、異なるsample rate、壊れたメタデータ、Undo／Redoを検査した。`dls_pcm_splice`は共有Waveの継承／明示loop、後続Waveとpool cue、空Regionの無音、貼り直し後の試聴を検査した。
- Apple M1 Pro、macOS 15.6.1のRelease GUIで、Segmentが参照するWaveの全削除を拒否し、元の48,000 framesが残ることを確認した。12,000〜18,000をCutして42,000 frames、Undo／Redoしてから末尾へPasteし48,000 framesに戻した。そのPCMをDLSの3,000 frame目にPasteした。44.1 kHzの隣のWaveはPasteが無効で、48 kHzのWaveとDLSをProjectに保存した。
- 最終Releaseの別の作業コピーで波形にフォーカスし、Command+X／Vで1 frameを取り除いて元の位置へ戻せることを確認した。編集前のバイト列に戻った状態で保存確認なしに終了した。
- 保存物をアプリとは別のRIFFパーサーで照合した。Waveの48,000 framesとDLSの30,000 framesは期待値に全バイト一致した。Wave loopは開始12,000・長さ9,000、DLSのWave loopは開始1,000・長さ15,000、明示Region loopは開始2,000・長さ10,000。隣のWave、ID、Regionの参照、Segmentファイル全体を保持した。
- Releaseを別プロセスで起動してProjectを再読込し、48 kHzのCore Audio callbackでDLSとWaveの両方のPCMを読み、Stopでpeak 0、再演奏で発音することを確認した。音響録音・聴取と原版の新たな動的比較は未実施。

生成コード、独立検査`audit.py`、保存前後のファイル、`independent-audit.json`、`reopened-audio.json`は`local/evidence/r4-pcm-clipboard/`に保存した。残るR4はWave文書とDLS pool間の文書単位の変換、波形の拡大・ループ編集補助、配置の複数選択や動的Variation等。
