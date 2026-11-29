# Project TreeとAudioPathのドラッグ像

Retinaの作業領域で、Project Tree行、AudioPathのPalette行とEffects Listセルを掴んでいる間の像をReskiaで作る経路を追加した。TreeはJUCEが距離と対象行を判定した時点で描画済みの画像を渡し、PaletteはListBoxの行キャプチャを差し替える。Effects Listでは押下点を基準にした透過を保持する。切替を外した場合と描画失敗時には比較用のJUCE経路を使う。TreeとPaletteの独立窓はAppKitバッキング、セルの像はAudioPath子文書のバッキングへ描く。[Treeのドラッグ](../../apps/desktop/src/Main.cpp#L145) · [Palette](../../apps/desktop/src/editors/AudioPathEditor.cpp#L51) · [Effects List](../../apps/desktop/src/editors/AudioPathEditor.cpp#L367) · [画像と窓](../../apps/desktop/src/appearance/ReskiaDragImage.cpp)

通常構成とReskia構成のarm64 Releaseで、CTestは各159件成功した。ZIPを別ディレクトリに展開し、arm64、署名と同梱Reskiaの参照を確認した。展開した実行ファイルのSHA-256は `7741f610817ecc57b02ed55766d0b6d4df493d9db8ffe5af8ad1428af25bc5c7`。同じ候補・AppKit窓・Retina 2倍で `PRODUCER_APPKIT_RESKIA_FRAME` を切り替えた。素材は `local/` の別々の作業コピーで操作した。操作スクリプト、入力・実行ファイル・ソースのハッシュ、画像、ログとWAVは外部ディスクの `scratch/reskia-drag-images.JUlRCi/` にある。

## Project TreeとWave配置

- `Layer Study.pro` を日本語1280 ptで開き、TreeのChime.wvpをWaveのヘッダーとレーンへドラッグした。ヘッダーで禁止されたドロップ、レーン上でEscを押してからボタンを離した状態、通常の配置を順に比較した。禁止と取消しでは保存しても入力の全ファイルが一致した。有効な配置は両方式で同じレイヤー・時刻・Variationとなり、Undoで入力と全バイト一致、Redo・保存・別起動で再現した。
- 保持中のドラッグ窓は両方式とも134×16 ptで、3つの位置が一致した。有効位置の比較領域8,576画素の差は最大2階調。Reskiaの通常ログで、行のラスタ、独立窓の経路選択、268×32 pxのバッキング描画を確認した。保存後の `Layer Host.sgp` のSHA-256は `238bbf097464e6a328a7e0d143f89e830ee88ccad46856f83720b67140bd81e2`。証拠は `tree-*/wave-reskia/` と `drag-pixels.txt`。[Waveの配置基準](macos-reskia-tree-drag-2026-11-29.md#waveの許可と禁止の表示)
- `Windows Focus Baseline.pro` の日本語900 ptで、Tree行からフォルダーを移動し、Optionを保持して元の場所へ複製した。両方式で移動先と複製先の階層、既存ファイルの内容が一致した。証拠は `tree-*/tree-reskia-folder/`。[フォルダーの比較基準](macos-reskia-tree-drag-2026-11-29.md#フォルダーの移動と複製)
- `Layer Study.pro` のProject Treeを浮動化し、独立した浮動窓からChimeの行を掴んで作業領域に移した。両方式で16 pt高の独立した像が表示され、Escと解放で消えた。Projectのファイルは入力と全バイト一致した。Reskia側で浮動Treeからの生成と独立窓の経路選択を確認した。証拠は `tree-*/wave-reskia-floating/` と `floating-row.log`。

## AudioPath

`Path Designer Proof.pro` の英語1280 ptでPaletteのWavesReverbを掴み、Effects Listまで運んでEscで取り消した。窓の位置と237×21 ptの寸法が一致し、比較領域19,908画素の差は最大2階調。取り消したことを保存バイトで確認した。その後、既存のSendをマウスで並べ替えた。押下中は子文書内にドラッグ像を表示し、解放でFirst Take→Sendに移った。Undo／Redo、Assign to Primary、埋め込んだSegmentの保存、別起動で宛先4と減衰−900を照合した。保存したAudioPathとSegmentはそれぞれ両方式で全バイト一致。ログでPaletteのReskiaラスタと474×42 pxのAppKitバッキング、セルのReskiaラスタと子文書の部分更新を確認した。証拠は `audiopath-*/audiopath-reskia/` と `palette-pixels.txt`。[AudioPathの比較基準](macos-reskia-audiopath-2026-11-29.md)

## 音声

保存結果から通常のPlay From Startを実行した。48 kHzの実機Core Audioは両方式ともWaveが96,000 Waveフレーム、AudioPathが72,000 DLSフレームを処理し、期限超過と外部コールバック欠落は各0件。別プロセスのオフライン試験で、Waveの0〜6,144 tickとAudioPathの0〜3,072 tickのWAVは各素材で全バイト一致した。SHA-256はWaveが `12760d9e034e7cfd7f3e0e2bd694c5f32fe892adc722d5adbb29aca65f57868f`、AudioPathが `f853eea09449a9cf7f789d6b506bfdbad5a39fe92cc50288a711b330def08ae0`。証拠は `audio.log` と各作業コピーの `offline/`、実機ログの `playback/finished.json` または `reopened/playback.json`。

## 描画面の失敗と復旧

同じ展開候補で描画面の失敗を強制し、Tree行の像をJUCEへ切り替えたことをログに記録した。失敗中の禁止ドロップ、Esc、配置、Undo／Redoと保存が成立した。強制を解除した別起動で保存値を保持し、再度のドラッグではReskiaを使った。証拠は `tree-forced/` と `force-*.log`。

## 残件

掴んでいる間の像を受け入れた。終了時の120 msの戻り・フェードでは、JUCEの `DragImageComponent::dismissWithAnimation` が再キャプチャ用のプロキシを作る。この経路を解消する際は、解放とEscの実際の対象判定、復帰方向と透過、フィードバックマーク、ドロップによる再編集を照合する。浮動Treeからの有効なドロップ、長い表示と倍率往復、Helpの連続スクロールと時間の比較も残る。展開候補全体の統合検証と既定切替を続ける。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
