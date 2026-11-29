# BandとChordMapの独自描画をReskiaで比較

Bandの表、ミキサー、ダウンロード鍵盤と、ChordMapのルーラー、音名パレット、Signpost表、節点・接続点・選択表示をReskiaに接続した。描画には従来の座標と寸法を使い、選択、ドラッグ、履歴、保存は既存の操作経路を通る。[移行計画](../plans/macos-reskia-rendering-migration-plan.md)

証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/band-chord-map/`。候補の実行ファイルSHA-256は `8ec43774b52ac742f2b899fd808f9ac07f9c8a25cbe283266e52c53b8eff46ca`。通常構成とReskia試作構成のarm64 Releaseをビルドし、CTestは各159/159。同じ試作バンドルを `PRODUCER_RESKIA_EDITORS=0` と `=1` で起動し、日本語・1280 pt幅・Retinaで比較した。

| 文書 | 入力のSHA-256 | 保存後のSHA-256 |
| --- | --- | --- |
| `local/evidence/r7-band/Band0.bnp` | `73311fbd708904e387d503b410a4145701f3c407c3bb5e4f49cefc594bcba24c` | `0022d3b8fc8633f19a35bd27572dd99bf15fa4004f569ea1caa0d32d2f98c54b` |
| `local/evidence/wgui-9ceedcdd/WGUI-15-02/inputs/gui/EditMap.cdp` | `a32143fc657d703e944b5533f44a83af3e9a6292fbe6ab2423ae015127d2859a` | `39129dcf9a2d735714a0497a5dc8f118b1eb7f854897a6712a681a1baa0e10f5` |

## Band

- 両方式で中央の重なるマーカーをクリックしてPChannel 10を選択。2倍画像の `(1500,535)` から `(1440,587)` へドラッグすると、Pan R1／Vol 64からPan L13／Vol 49へ変わった。［ダウンロード鍵盤］の `(1048,945)` から `(1122,945)` をドラッグし、Undo 2回で変更済みマークが消え、Redo 2回で戻った。［ファイルを保存］で確定した。
- `band-juce-matched` と `band-reskia` のBNPは全バイト一致。RIFFの `bins` を独立に読み、PChannel 10のパン値64→50、音量64→49、MIDI鍵域0〜127→59〜66を確認した。別プロセスの `reopened.png` でミキサー上の移動後の配置を比較し、Reskia側の `runtime.log` で表、ミキサー、鍵盤のCPUラスタ実行を確認した。

## ChordMap

- ［コード進行とサインポスト］で、2倍画像の `(841,600)` から `(865,630)` に2EM節点をドラッグした。続いて1BMの上側接続点 `(722,364)` を `(865,630)` にドラッグし、接続先を2EMに変更した。Undo 2回とRedo 2回で変更済みマークの消失と復帰を確認し、［ファイルを保存］で確定した。
- `chordmap-juce` と `chordmap-reskia` のCDPは全バイト一致。RIFF差分では、節点3の `mcxy` が `(120,138)`→`(132,153)`、`ncsq` の接続先が2→3。Weight 37と拍数4／4は維持された。別プロセスの `reopened.png` で移動後の節点、接続線、Signpost表を両方式で照合した。Reskiaのログにはルーラー、パレット、Signpost表、グラフ、節点、接続点、選択表示のCPUラスタが出力された。

別起動の1280×760画像で再表示された位置は一致した。RGBの画素差は全972,800画素中Bandで11,579、ChordMapで69,090。文字・罫線・塗りの画素差を含む。画面編集とファイル復元を検証し、このケースの音声コールバックは測定対象外とした。
