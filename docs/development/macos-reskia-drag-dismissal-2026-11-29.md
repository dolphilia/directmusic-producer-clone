# ドラッグ終了時の戻りとフェードをReskiaで提示

Project Tree行、AudioPathのPalette行とEffects Listセルでは、ドラッグ終了時も保持中に作ったReskia画像を使う。解放またはEscの直前にその像を別の表示に引き渡し、JUCEのドラッグ制御はドロップ・取消しを処理する。120 msの移動と透明度は既存のアニメーターを使い、画像を再キャプチャするプロキシの代わりにアプリのReskiaバッキングへ描画する。離れた一時窓と、AudioPath子文書内の表示で同じ手順を使う。[終了処理](../../apps/desktop/src/appearance/ReskiaDragImage.cpp) · [保持中の画像](macos-reskia-drag-images-2026-11-29.md)

通常構成とReskia構成のarm64 ReleaseでCTest各159件成功。署名を確認し、ZIPから別ディレクトリへ展開した実行ファイルのSHA-256は `8acce79224553d6ba6674220a39ce304110223225442278a8d5809df7f37b6de`。Gitベースは `d9ecc76d`。外部ディスクの `scratch/reskia-drag-dismissal.QuMezR/` に `input.sha256`、`source.sha256`、`expanded.sha256`、`source-status.txt` を保存した。採取画像・実行ログ・比較手順は同じ場所の `live/` にある。比較は同一展開候補、AppKit窓とRetina 2倍のまま `PRODUCER_APPKIT_RESKIA_FRAME` で提示だけを変更した。試験ごとに同じ入力から別のProjectコピーを使った。

## Wave配置と終了時の窓

`Layer Study.pro` の日本語1280 ptで、Project TreeのChimeをTimelineにドラッグした。WaveのヘッダーはJUCEの入力上はドロップ対象に属するため、配置が禁止される位置で離すと像はその場で薄くなる。配置を受け入れるレーンでも解放位置を保持して薄くなる。EscではTreeへ向かって像が戻る。両方式の実機で各ケースの像の134×16 pt、位置、透明度の低下を記録した。Reskia側のログに、3ケースの終了時にAppKitバッキングで描画された記録がある。

従来とReskiaの有効配置で、像の解放位置はともに画面座標 (598, 230)。Esc前の座標は (486, 228) で、採取されたアニメーション窓は両方式で左へ移り透明度が低下した。採取時刻はウィンドウ一覧を取得した時点で、表示フレームの時刻とは別に扱う。禁止とEscでは入力のファイルを保持し、有効配置はUndo／Redo、保存、別起動まで同じ結果となった。証拠は `tree-*/wave-reskia/`、`release-{invalid,escape,valid}.json` と `dismissal-samples.txt`。[Wave配置の比較基準](macos-reskia-drag-images-2026-11-29.md#project-treeとwave配置)

## AudioPathとフォルダーの回帰

英語1280 ptの `Path Designer Proof.pro` でPaletteをEscで取り消すと像はPalette側へ戻り、Effects List内のSendの解放では像がその場で薄くなった。Reskia側のログにPaletteの独立バッキングとEffects Listの子文書内での終了描画がある。Sendの並べ替え・Undo／Redo・保存・別起動で両方式の値を確認した。日本語900 ptの `Windows Focus Baseline.pro` のフォルダー移動とOptionを保持する複製も再試験した。証拠は `audiopath-*/audiopath-reskia/`、`tree-*/tree-reskia-folder/` と `pairs.log`、`folders.log`。

Wave配置とAudioPathの保存データをそれぞれ通常のPlay From Startから再生した。実機Core Audioは両方式とも48 kHzで、Waveは96,000 Waveフレーム、AudioPathは72,000 DLSフレームを処理した。期限超過と外部コールバック欠落は0件。オフラインの範囲WAVは素材ごとに全バイト一致した。ハッシュはWaveが `12760d9e034e7cfd7f3e0e2bd694c5f32fe892adc722d5adbb29aca65f57868f`、AudioPathが `f853eea09449a9cf7f789d6b506bfdbad5a39fe92cc50288a711b330def08ae0`。証拠は `audio.log` と各ケースの `offline/` と実機の `playback/finished.json` または `reopened/playback.json`。

## Treeの標準挿入マーカー

英語1280 ptの `S3 Study.pro` で `Tone.wvp` をDLS CollectionのWavesへドラッグした。JUCEが位置と対象を決める挿入線と対象グループの矩形は、Treeの子ビューとしてReskiaの親バッキングに描かれた。採取領域の赤いマーカーの範囲は両方式で一致し、検出画素は2,032対2,038。Escで両マーカーが消え、入力ファイルはそのままだった。通常の解放ではToneが追加され、保存したDLSの2本のPCMは各1,600バイトで一致した。保存物の差は追加Waveの2つの生成GUIDフィールドだった。両方式とも別起動で同じCollectionにToneが2行表示された。証拠は `marker-*/dls-reskia/`、`marker-pixels.txt`、`marker-riff.txt` と `markers-reopen.log`。[標準マーカーの描画](../../third_party/JUCE/modules/juce_gui_basics/widgets/juce_TreeView.cpp#L899)

## 描画の強制失敗と復帰

同じ展開候補に `PRODUCER_RESKIA_TEST_SURFACE_FAILURE=1` を設定するとTree行の像がJUCEで表示され、ログに失敗理由が出た。そのままWaveを配置し、Undo／Redoと保存まで続けた。設定を解除して同じProjectを開き、Reskiaによる表示と保存の復元を確認した。続けて別の時刻にWaveを追加し、Reskiaの終了描画のログを採取した。新しい保存のSHA-256は `7c2f35b126b820df5a249401a5770f0b5a6b58efb1d96e78fe95b91c64baa374`。再起動後も保存ファイルと対象Segmentを確認した。証拠は `tree-forced/wave-reskia/` と `recovery-save.sha256`。通常のTree・AudioPath・マーカーの実機ケースでは、今回のドラッグ経路に描画失敗やバッキング未接続のログは出なかった。対象ログは `ordinary-drag-logs.txt`。

## 次の照合

日英Helpの長い記事を連続スクロールし、同じ窓と倍率で旧経路とReskiaの描画・提示時間を計測する。浮動Treeから有効なドロップを行う追加ケース、倍率が異なる実機画面間の移動、対象面全体の統合検証は台帳に引き継ぐ。[Helpの前回比較](macos-reskia-appkit-auxiliary-2026-11-29.md#オフラインhelpとシステム印刷) · [残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)

## 浮動Treeからの配置

Helpの倍率切替を修正した後の展開候補、SHA-256 `f18a7de931b3653691aae9d05e14d7a4c116e18f4c254c9405a135c986c10d66` で追試した。日本語1280 pt・Retina 2倍の `Layer Study.pro` で、Wave Partを開いて拡大し、Treeを浮動化した。浮動窓のChimeをメイン窓の有効レーンまで移すと両方式で配置プレビューが出た。Escではファイルを保持し、通常の解放では配置、Undoによる元の保存値への復帰、Redoと保存が成立した。別プロセスでLayer Hostを開き、両方式の保存SGPが全バイト一致した。保存SHA-256は `65fe79ddcf30122c9d4a58749e78aaeff72f89180f4d71589114d5b465b7b6bd`。Reskiaのログで保持中の独立バッキングと終了時の戻り・フェードを確認した。外部ディスクの `scratch/reskia-help-scroll.Cu4laC/live/floating-tree/` に手順、画像、ログがある。[候補のビルドと倍率の記録](macos-reskia-help-scroll-2026-11-29.md)
