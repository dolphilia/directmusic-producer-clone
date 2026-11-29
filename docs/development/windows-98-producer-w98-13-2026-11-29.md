# W98-13 Band・DLS・Wave

2026-11-29 JST。UTMのWindows 98 SE - Producer Trial、DirectMusic Producer 5.3.0.900、800×600 px・16ビット・96 DPI。Project Tree、Standard Toolbar、Transport Controls、Status Barを表示し、子窓を最大化。入力は独立した `C:\W98\W9813\QuickStart\`。CD由来の5ファイルは原版で開く前にSHA-256を照合した。Windows MediaのCHIMES.WAVとTADA.WAVを同じフォルダーにコピーし、停止中のFATから元とコピーの一致を確認した。[CDの入力SHA-256](../../local/evidence/win98-producer-screenshots/W98-13/2026-11-29/quickstart-guest-before.sha256) · [2本のWaveの来歴とSHA-256](../../local/evidence/win98-producer-screenshots/W98-13/2026-11-29/wave-inputs.sha256)

| 図ID | 操作と観測 |
| --- | --- |
| W98-13-010〜019、090 | TreeのHeartlnd.stp → Heartland → Bands → Defaultを開く。左にPCh#、PCh Name、Instrument、Oct、Trans、Priority、右にPan／Volumeの格子。PChannel 1の選択で格子マーカーが赤くなり、保持中に移動した。解放後はPan L2／Vol 103。PChannelの行をダブルクリックし、音色ボタンのOrgan分類からOrgan 1を確定。Rangeチェックで上下限の欄が有効になった。 |
| W98-13-020〜027、091 | 新規のDLS Collection1でInstrumentsを右クリック。WaveなしではInsert Instrumentに警告が出た。WavesのInsert WaveでCHIMES.WAVを読み込み、Instrument 0, 1, 0を挿入。Projectを保存してからInstrumentを開いた。鍵盤、DLS1のRegion、初期鍵域C0〜G10とVelocity 0〜127、Volume Envelopeを確認。鍵盤押下中にリージョンが選択され、TreeにもRegionが現れた。 |
| W98-13-028〜034、092 | RegionのF11でRegionとSample/Playbackを切り替え、Override Wave Settingsによる無効と有効を比較した。鍵域上限をC8、Velocity下限を8に設定。Volume Attackの不正入力で数値警告が出た。全選択し直して0.100秒を確定するとEnvelopeの左辺に傾斜が出た。 |
| W98-13-040〜050、093 | RegionのEditからCollection内のCHIMESを開く。22,050 Hz、16ビット、ステレオ、13,921サンプル。範囲ドラッグ中と解放後の赤い選択、Snap To Zero、Set Loop From Selectionを撮影。選択の2335〜8084をForwardに設定。選択を解除して緑の始点を引くと、保持中は点線、解放後は1568。Undoで2335へ復帰。虫眼鏡でZoom 1:32から1:16になった。 |
| W98-13-051〜065、094 | 独立したCHIMESとTADAをFile → Insert Files into Projectで読み込み、heartlandにWave Trackを追加。CHIMESをTreeからドラッグするとストリップ見出しでは禁止、Layer aでは追加カーソル。配置開始は2:3:2:0。Wave Propertiesの参照候補を開いてEscで変更前を保持。TADAを確定すると開始は同じで波形と長さが変わり、UndoでCHIMES、RedoでTADAになった。TADAのままSegmentとProjectを保存した。 |
| W98-13-066〜069 | Projectを閉じて開き直し、タイムラインのTADA、DLS Instrumentの鍵域・速度域・Attack、WaveのForward範囲、Band DefaultのOrgan 1・Pan L2・Vol 103・Rangeオンを確認した。この再読込は同じProducerプロセスで実施した。 |

保存DLPの2つのRegionは鍵域0〜96、速度域8〜127。各WaveのPCMを照合した結果、単独WVPは元のWAVのPCMと一致し、DLPはCHIMESの左・右を各モノラルWaveとして同じサンプル列で保持していた。DLPのWaveの保存ループは2335から5750サンプル。Region側には始点1568、長さ6517が残った。Regionの実際の再生にどちらが適用されるかは採取していない。鍵盤押下中の実音と音声出力は未確認。[保存した10ファイルのSHA-256](../../local/evidence/win98-producer-screenshots/W98-13/2026-11-29/saved-files.sha256) · [RIFFとPCMの照合](../../local/evidence/win98-producer-screenshots/W98-13/2026-11-29/saved-riff-verification.json)

## macOSで比較する箇所

Bandは格子マーカー、一覧選択、設定値の連動と、音色を確定したときの反映を照合する。WGUI-13-01では鍵盤のオクターブ表記とリージョンの鍵域、Velocity範囲、Envelopeの曲線と入力警告、Overrideによる無効化を確認する。WGUI-13-02ではTreeからのドラッグ時に禁止と追加を切り替える境界、確定するLayer、参照変更で固定する開始位置と更新する長さ、取消しとUndoを照合する。Wave Designerではステレオの両段を横切る選択色、ループ線、仮ガイド、ズーム表示を比較する。[MacのBand Designer](reconstruction-r7-band-2026-11-12.md) · [WGUI-13](../plans/macos-windows-gui-followup-9ceedcdd-plan.md#wgui-13-dlsとwave) · [MacのWaveループ編集](reconstruction-r4-wave-loop-tools-2026-11-11.md)

## 証拠と次の操作

原図55点、詳細5点。作業先は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/W98-13/2026-11-29/`。保管先はCT2000X8の `archive/2026-11-29/scratch/win98-producer-screenshots/W98-13/2026-11-29/`。サイズとSHA-256を照合した。[図索引](../../local/evidence/win98-producer-screenshots/W98-13/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-13/2026-11-29/archive.sha256)

次はW98-14。独立した `C:\W98\W9814\QuickStart\QuickStart.pro` を開き、Heartlnd.stpのStyle DesignerでPattern／Motifの一覧とDefault Bandの候補を採る。
