# Band・DLS・WaveとChordMap Signpost表の統合試験

前回と同じ署名済みarm64展開候補を使った。実行ファイルのSHA-256は `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。両Release構成のCTest各159件と描画面の強制失敗・復旧は、同じ候補での結果を引き継いだ。英語、1280 pt、Retina 2倍で両方式ともAppKit窓を使用し、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_APPKIT_RESKIA_FRAME` を旧方式で0、Reskia方式で1にして比較した。アプリの実装は前回の候補から変更していない。[前回の統合試験](macos-reskia-chordmap-integration-2026-11-29.md) · [CTestと強制失敗からの復旧](macos-reskia-auxiliary-integration-2026-11-29.md) · [以前の個別受入](macos-reskia-editor-surfaces-2026-11-29.md)

## Bandのミキサーとダウンロード鍵盤

`Band0.bnp` のRoom（PChannel 10）を選択した。ミキサーの10番を画面座標 `(799,297)` から `(768,325)` に、ダウンロード鍵盤を `(569,498)` から `(606,498)` にドラッグした。解放前のプレビューと解放後の表示を採取した。RIFFを解析し、Pan 64→50、Vol 64→48、鍵域MIDI 0〜127→59〜66と、PChannel 1・2のデータの一致を確認した。

ミキサーだけを保存した段階、鍵域も保存した段階、Undo 2回とRedo 2回の各保存ファイルは両方式で全バイト一致した。Undo 2回で入力のSHA-256 `73311fbd708904e387d503b410a4145701f3c407c3bb5e4f49cefc594bcba24c` に戻った。Redo後のSHA-256は `4a42724a3c3f52055695c3df2009ad8795e2075b0429ec37e0e33f9332c900ed`。Add/Remove PChannelsでPChannel 3を追加してからCancelを押した。保存内容はRedo直後と一致し、別起動した表には1・2・10だけが表示された。10を選択すると `Pan L13 Vol 48` と鍵域の色が復元された。

採取した表の空白31,200画素とミキサーの格子8,800画素は全画素一致した。鍵盤115,948画素内のRGB各成分の最大差は2だった。ミキサーの10番ラベル周辺とPChannelダイアログの文字には画素差があり、比較した選択・読取値・操作位置は一致した。通常トレースでBandの背景、表の背景・行・セル・枠、ミキサー、鍵盤、PChannel選択の行とボタンのAppKitへの出力を確認した。単体Bandでは設定の編集と復元を扱った。[Bandの描画と入力](../../apps/desktop/src/editors/BandEditor.cpp)

## DLS InstrumentとWave

| ケース | 通常操作と保存 | 入力文書 → 保存文書のSHA-256 |
| --- | --- | --- |
| `S3 Study.pro` の `S3 Collection.dlp` | Instrument 1のC5〜E5 RegionをTreeから開き、Sustain 100.0%→80.0%を編集した。Undoで100.0%、Redoと別起動で80.0%が表示された。RIFFに0.8のSustain接続が追加され、PCMは一致した。 | `c1f75cdb568db07e63ee5ff72aa58d09b704a032612b326c719bd0d14a6ab5be` → `1512c2f031a06e9f1018a80b06e082219036eb26f834a5833671c93aa5d6e840` |
| `Stereo.wvp` | PCM 10,910〜15,382を選択し、拡大・縮小後も同じ範囲を保持した。ループ終端のドラッグ、Undo／Redoと別起動を照合した。開始フレーム1,000と全PCMを保持し、ループ長は4,000→5,144になった。 | `f0d2b345ce494f446f9d43657b4a0b6e48a51398aaacbb9967924fc7b01a2e68` → `fd491a8d8a8d3bd5cb4dc7df49785eeb38298a55fb43d35926fac5aac5cd9b46` |
| `Layer Study.pro` の `Layer Host.sgp` | Wave Part 1のChimeで、選択済みの唯一のVariation 1が保護されることを確認した。Variation 2を有効にし、3以降が無効のまま表示されることを照合した。Undo／Redoと別起動を確認し、RIFFではChimeのVariationマスクだけが1→3になった。 | `0b8a28bbb10f068f291474a7e3b2ac7e7fef917436058450aa05e982136cbbbf` → `6dc77213eae7518aacb658bccef21bc51137e54aed23a0955bffc95cc5fdedf9` |

両方式の保存文書はケースごとに全バイト一致した。通常トレースでDLSの文書背景・Instrumentパネル・鍵盤・音量エンベロープと、Waveの文書背景・波形・項目およびPropertiesの読取枠のAppKitへの出力を確認した。DLS背景・パネルの塗りとWave背景の比較領域は全画素一致した。Variationsの読取枠の上罫線536画素は一致し、文字を含む10,184画素のうち374画素は異なった。Variation 1〜3の有効状態・選択値・矩形はAXで一致した。[DLSの描画と入力](../../apps/desktop/src/editors/DlsEditor.cpp) · [Waveの描画と入力](../../apps/desktop/src/editors/WaveEditor.cpp)

別起動後のCore Audioでは、DLS鍵盤が両方式で24,705フレーム、ピーク0.0185160を出力した。Wave試聴のピークは両方式で0.1577701。手動StopまでのWaveフレーム数はReskia 29,696、旧方式28,160だった。停止後のピークとルーティング欠落は両ケース・両方式で0だった。オフライン書き出しのS3 Studyの0〜3,072 tickとLayer Studyの0〜6,144 tickは、両方式・先行候補でケースごとに全バイト一致した。48 kHz・16-bitステレオで、S3 Studyは96,000フレーム、SHA-256 `bc2b63a25814bf833fdb2673b000929c812698515e3d63dfaa4868a1ee5556ba`。Layer Studyは192,000フレーム、SHA-256 `981ea6133e467d9db633bba6744a3767e27a4dd0f6760919e33ee33290ed231f`。

## ChordMap Signpost表

`EditMap.cdp` の「コード進行とサインポスト」で1BMのセルを右クリックした。両方式でPasteが無効と表示され、Escで閉じてもグループは変わらなかった。`Group B for 1BM` のセルをクリックし、選択表示、Undo／Redo、別起動後のOnを確認した。RIFFの `spsh` で1BMのグループマスクは1→3となり、ほかのバイトは一致した。Undoで入力のSHA-256 `a32143fc657d703e944b5533f44a83af3e9a6292fbe6ab2423ae015127d2859a` に戻った。Redo後のSHA-256 `de7b5c900f041d3e888f78d05ffb05197c6a912e521e5a2da45ee5143961f68b` は両方式で一致した。共通見出しに加え、Signpost表の見出し・行・セル、専用のポップアップ背景と項目のAppKitへの出力を通常トレースで確認した。[Signpost表の描画と入力](../../apps/desktop/src/editors/ChordMapEditor.cpp#L123)

## 再実行と残件

証拠と操作スクリプトは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-band-integration.33mKgR/` にある。`accepted.app.path` が実行したバンドルを指す。新しい作業コピーのある試験ディレクトリで `zsh run-band.zsh direct edit`、`legacy edit`、続いて両方式で `reopened` を実行する。DLSとWaveは `editors-next/` にある。DLS・Wave文書・Wave項目の順に `zsh run.zsh dls reskia edit` と同じ形式で対象（`dls`、`wave-doc`、`wave-item`）、方式（`reskia`、`juce`）、段階（`edit`、`reopened`）を指定し、続いて `zsh offline.zsh` を実行する。素材は `fixture/` と `editors-next/materials/`、入出力一覧は各試行の `input.sha256` と `final.sha256` にある。画面・AX・ログ、`verify.py` のバイト・RIFF・音声照合結果 `verified.json`、画素比較 `band-pixels.json` と `editors-next/pixels.json` を採取した。

Signpost表は同じ証拠ディレクトリの `signpost-next/` にある。新しい作業コピーを用意し `zsh run-graph.zsh direct edit`、`legacy edit`、続いて両方式で `reopened` を実行する。`signpost-menu.png` は無効Pasteの表示、`signpost-menu.items.txt` は有効なメニュー項目、`verified.json` は保存の照合結果を記録する。

今回のReskia側10実行を前回の集計に追加し、同じ候補の通常77実行で描画名183種類を確認した。`covered-routes.json` の観測範囲で暗黙のJUCE描画・合成は0件だった。Bandの無効・狭幅状態、DLSの別Regionや別タブ、Waveの未確認のタブと無効条件、Signpost表のCadence編集や貼り付けは台帳に引き継ぐ。全対象面の統合受入と倍率の異なる物理ディスプレイ間の移動が残っているため、既定切替は保留した。[台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md) · [移行計画](../plans/macos-reskia-remaining-rendering-plan.md)
