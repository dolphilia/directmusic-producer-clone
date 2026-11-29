# 狭いBand子窓・WaveとDLS専用Properties・Signpost表の統合試験

署名済みarm64展開候補 `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c` を使用した。配布用ZIP `secondary.zip` のSHA-256は `bd990008e3c7c1e287e515d0450f7106ed53ca0aaddd6e7ec66a3f5beca88028`。同じ候補のRelease CTest各159件と描画面の失敗・復旧は先行結果を引き継いだ。両方式でAppKit窓を使い、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_APPKIT_RESKIA_FRAME` を旧方式で0、Reskiaで1にした。検証対象のアプリに実装の変更は加えていない。[候補の構築・CTest・強制失敗](macos-reskia-auxiliary-integration-2026-11-29.md) · [前回のBand・DLS・Waveの統合試験](macos-reskia-band-wave-dls-integration-2026-11-30.md)

## 900 ptのBand子窓

英語・Retina 2倍で `Band Study.pro` を開き、SegmentのBands行の `Band0` をダブルクリックした。ツールバーのTile Verticallyを押すと、左に親Segment、右にBand子窓が並んだ。右の子窓では表の直下にミキサーの格子があり、上の行にはPChannel 1のOrgan 1、無効表示のPChannel 2のPiano 1、PChannel 10のRoomが並んだ。PChannel 2と10を順に選択した。縦スクロールでボタンと鍵盤の位置が25 pt上に移り、逆方向のスクロールで元の座標に戻った。

Add/Remove PChannelsで3を一覧に加え、Escで閉じると子窓に1・2・10を保持した。コレクションを含まない同ProjectでAssign DLSを開くと、DLS CollectionsとOKが無効になり、Cancelで同じBandに戻った。Band子窓を閉じるとSegment1のBands行と現在位置 `1:4:576` が残った。整列、スクロール、両ダイアログ、親への復帰のAX値と矩形は両方式で一致した。ProjectとSGPのSHA-256は両方式で入力と一致した。

表の空白58,800画素とスクロール後の格子41,580画素は全画素一致した。鍵盤を含む44,460画素のRGB各成分の最大差は2だった。PChannelの文字を含む行には画素差があった。通常トレースで親・子のAppKitバッキングと、Bandの表・ミキサー・鍵盤、PChannel一覧、DLSの入力と読取欄の出力を確認した。[狭い子窓の配置](../../apps/desktop/src/editors/BandEditor.cpp#L419) · [狭いBand子窓の先行試験](reconstruction-r7-band-2026-11-12.md)

## 楽器が入ったDLSの割当

別の素材 `BandProject.pro` を英語1280 pt・Retina 2倍で開き、Standalone BandでAssign DLSを実行した。`Mac Tone` の一覧行、Bank Hi 0、Bank Lo 0、Patch 41、確定と取消しのボタンを通常表示で確認した。両方式で同じAX値と矩形になり、Reskia側では一覧行・一覧枠・フォーカス・読取欄のAppKitへの出力を確認した。CancelではProject全ファイルのSHA-256を保持した。OK後にUndoして保存すると元のBNPに戻り、Redo後に保存・別起動して同じ割当を確認した。`Standalone Band.bnp` の入力SHA-256は `63025f5029e862f2d5c5553a01cdc8c5f7b8061e31d4f58e9f0130a72522bc42`。保存後は両方式と先行候補で `4fb0af0a1a920893541f25b7bb88553c2f567b8faafc8831b681962987d57b21` と一致した。[DLS割当の先行受入](macos-reskia-warning-reference-integration-2026-11-29.md#dls楽器選択)

## Wave項目とDLSリージョンの専用Properties

日本語1280 ptで `Layer Study.pro` を開き、ChimeのWaveタブでEndをロックした。End Secの上下スピンは無効になり、ロック解除後はLoop、Variations、Performanceへ移れた。Performanceの減衰を `-6.15 dB` にしてApply Placementで確定した。Undoで `0.00 dB`、Redo・保存・別起動で `-6.15 dB` を確認した。RIFFで変化したのは `Layer Host.sgp` の該当項目の `waih` の減衰だけで、両方式・先行候補の保存SHA-256は `65a3e87630c2782cc57fb68c3a6ef8075ca529da1b5c5dac0f612f832625bb16`。入力SHA-256は `0b8a28bbb10f068f291474a7e3b2ac7e7fef917436058450aa05e982136cbbbf`。[Waveの先行試験](macos-reskia-specialised-integration-2026-11-29.md#wave項目のタブ範囲ロック減衰)

日本語900 ptで `BandProject.pro` の `Mac Tone.dlp` のInstrument 1、C4〜C7リージョンを開いた。減衰の上書きを有効にして `15.39 dB` に設定し、微調整は `0.00` の無効状態を維持した。Undoで減衰 `0.00 dB` の無効状態、Redo・保存・別起動で `15.39 dB` と有効状態を復元した。RIFFで変化したのは当該リージョンの `wsmp` の減衰だけ。両方式・先行候補の保存SHA-256は `0c7141b29cd69dfe75bb1692eb41a11c935f3bf93691b3ea6bb2351139ff89e1`、入力は `988c7a59af8f97f9bb17b62eca93d54e75121affd159d59c576ad6b3fadf6001`。[DLSリージョンの先行試験](macos-reskia-specialised-integration-2026-11-29.md#dlsリージョンの減衰)

EV2785上で両方式とも2倍と等倍を往復した。Waveのロックと減衰、DLSの上書きと無効な微調整で倍率切替前後のAX値・矩形が一致した。Reskia側の通常トレースでWaveの専用タブ・ロック・スライダーとDLSの専用スライダーのAppKitへの出力を確認した。試験終了時に2倍へ復元した。試験時に接続された物理画面はEV2785の1台だった。

編集後のコピーの0〜6,144 tickを48 kHz・16-bitステレオで書き出した。4本のWAVはいずれも192,000フレーム。WaveのSHA-256は `803956797c2a1f0ac8940bed1f6c0d6158b6adf3f4af974044ff45c47b96bd5c`、DLSは `230a6a6243bb5404fc492fb162849668e935a08e1b59f358225a37aa91ab3f35` で、それぞれ両方式と前回候補で全バイト一致した。別に実行したCore Audio診断では48 kHzの実機デバイスで発音し、Waveのピークは0.101491、DLSは0.168778で方式間が一致した。停止後のピークは両試行とも0。2回の再生の累積フレームはWaveがReskia 57,344、旧方式56,832、DLSがReskia 44,832、旧方式45,344だった。

## Signpost表のCadenceと貼り付け

英語1280 pt・2倍で `EditMap.cdp` を開き、1BMのC1セルをクリックして2CMのCadenceを追加した。Undoで空に、Redoで2CMに戻った。2CMのSPセルでCopyを選び、1BMのSPセルでPasteが有効になったことを確認した。Escで閉じるとCadenceだけを追加したCDPと一致した。改めてPasteを確定し、Undo／Redo後に保存した。別起動後、2行目のC1とSPの両方に2CMが表示された。Signpost表のセル・見出し・選択とメニューの背景・項目はReskiaからAppKitへ出力された。

RIFFでは、元の1BMにC1が追加され、貼り付けでは2行目のSPに格納された和声だけがコピー元の2CMと一致した。グループ設定、既に追加したC1、残りのSignpostとグラフを保持した。入力SHA-256は `a32143fc657d703e944b5533f44a83af3e9a6292fbe6ab2423ae015127d2859a`。Cadence追加後は `5b0d2d71517c14117ae31d3cfcd29a8f1c7bf8bee80e1374afc3a796152a994e`、貼り付け後は `0eb73b8b42609befe5b38e8f3194b37986141512fc94164cac49faff8f2cbb3b` で両方式が一致した。[Signpost表のグループ選択の試験](macos-reskia-band-wave-dls-integration-2026-11-30.md#chordmap-signpost表)

## 再実行と残件

採取した素材、画像、AX、トレース、入出力のハッシュは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-band-integration.33mKgR/band-narrow-next/` にある。`accepted.app.path` が起動したバンドルを指す。`Band Study.pro` と `Segment1.sgp` の入力SHA-256は `materials.sha256` に記録した。狭い子窓は新しい作業コピーで `zsh run-band.zsh direct compare` と `zsh run-band.zsh legacy compare` を実行する。画素比較は `pixels.swift` と `pixels.json` にある。割当は `assigned/` の `entry.zsh` に `dls-reference`、方式（`direct`、`legacy`）、段階（`edit`、`reopened`）を渡す。

専用Propertiesは `specialised/` で `TRIAL_SET=verified zsh entry.zsh wave direct edit` と同じ形式で対象（`wave`、`dls`）、方式（`direct`、`legacy`）、段階（`edit`、`reopened`）を変えて実行する。`display-scale.txt` に倍率履歴がある。`wave-riff.json` と `dls-riff.json` は保存値の独立照合。`zsh audio.zsh wave dls` の出力WAVと `core.json` は `audio/` にある。

Signpost表は `signpost-cadence-next/` の `run-graph.zsh` に方式と段階を渡し、`verify.py` でRIFFと復元を照合する。今回のReskia側9実行を前回の集計に追加し、同じ候補の通常86実行で描画名188種類を観測した。`covered-routes.json` の観測範囲で暗黙のJUCE描画・合成は0件だった。同じ候補で未確認のWave ToolsとWave Trackの標準タブ、全対象面の統合試験と倍率の異なる物理ディスプレイ間の移動を引き継ぐ。既定切替は保留した。[進捗と次の操作](../plans/macos-reskia-remaining-rendering-plan.md#進捗) · [台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
