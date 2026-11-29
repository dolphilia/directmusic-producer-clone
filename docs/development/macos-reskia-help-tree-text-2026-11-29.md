# Helpの索引・検索とProject Treeの改名をReskiaで描画

2026-11-29。Helpの索引・検索欄とProject Treeの改名欄を、PropertiesやScript Sourceと同じReskia描画切替へ接続した。入力・選択・確定と検索結果、改名前後のフォーカスは既存処理を使う。[Helpの入力欄](../../apps/desktop/src/appearance/HelpWindow.cpp#L91) · [Treeの改名](../../apps/desktop/src/Main.cpp#L726)

通常構成とReskia構成のarm64 ReleaseでCTestは各159件成功。署名済み候補のSHA-256は `d0fa689225aa20eae048c767730ce030c7d788bbd5b2d996fa7629788c42334f`。ベースは `d9ecc76d24957baf4ba44a608b47870a14746811`。同一候補・別々の素材コピーを `PRODUCER_RESKIA_CONTROLS=0/1` で比較した。候補、ソースと素材のハッシュ、実行ログ、画像、AX、再現スクリプトは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-help-tree-text.QvWbi8/` にある。

## Help

日英それぞれ、`Count Study.pro` を1280 ptのAppKitメイン窓で開いた。Retina 2倍でF1、本文リンクと戻る、索引、検索結果の空状態と記事への移動を通常操作で照合した。索引の `Pattern Track Properties`、検索の `Message Window` と「発音中の音を解放する」は、Command＋Aで選択した内容が両方式で一致した。矢印で選択を解除し、Returnで対応記事に移動した。入力欄の矩形は `(325,272,226,25)` ptで一致。Tabで結果一覧へフォーカスを移した空欄は、日英とも案内文と枠を確認した。文字の輪郭と、取得時のキャレットの点滅位相に画素差があった。

本文の文字倍率を変更し、履歴の戻る・進むとOSの印刷パネルの取消しを確認した。Command＋WでHelpを閉じ、フォーカスがメイン窓へ戻った。どの試行でもProjectのファイルは入力と全バイト一致した。証拠は `runs/{en,ja}-{juce,reskia}/`、`runs/*-placeholder/` と `text-pixels.log`。

## Project Tree

日本語の `Windows Focus Baseline.pro` を900 pt・Retina 2倍のAppKit窓で開いた。Treeの `DenseStrips.sgp` を展開し、文書行のF2で名前全体が選択されることを確認した。仮名の入力と選択表示を比べ、Escで名前を保持した。名前欄の矩形は `(126,215,92,16)` ptで一致した。再度F2を押して `Dense Strips Check` を確定した。EscとReturnのどちらでもフォーカスはProject Treeに戻った。Command＋ZとShift＋Command＋Zの後も、文書名は従来どおり変更済みの値を保持した。

保存した `DenseStrips.sgp` は両方式で全バイト一致し、SHA-256は `8f4f0a026bcbd225d164e730d0b2adb5a1457f6be583b2da1e038f7aadd31c4e`。他のSGP 6本は入力と一致した。TreeからVelocityに戻り、別プロセスで開いたDenseStripsのタイトルが保存名で復元されることを確認した。画像と操作記録は `runs/tree-{juce,reskia}/`。

3ケースのReskiaログに `Text editor content: Reskia CPU raster` があり、描画面の生成失敗は記録されなかった。Help・Tree固有のIMEとクリップボード、AppKitへの最終提示は継続項目。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
