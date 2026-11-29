# Project Treeの行・枝線・開閉と外枠の描画

段階2の最初の対象として、Project Treeの背景、ファイルと文書の行、枝線、開閉アイコン、ドック・浮動で共有する外枠に共通部品の描画切替を接続した。既存の行高・文字幅・選択色・入力処理を使う。[Treeの背景と枠](../../apps/desktop/src/Main.cpp#L112) · [行と枝線](../../apps/desktop/src/Main.cpp#L473)

通常構成とReskia構成のarm64 Releaseを構築し、CTestは各159件成功。署名済み候補のSHA-256は `cbd4033e64221dc3135be3a265b804ec8f1d9083725a56a78060f3ced5e5e80f`。ビルド・CTest・ソースのハッシュ、操作スクリプト、画素とRIFF比較は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/remaining-project-tree/`、作業コピーと実機証拠は `local/reskia-project-tree.H9g4cE/` に記録した。

900 pt・日本語・Retina 2倍のAppKit窓で、`local/evidence/wgui-5a6974aa/WGUI-06-01/integrated/work/` の `Windows Focus Baseline.pro` と7件のSGPを複製した。同じ候補で `PRODUCER_RESKIA_CONTROLS=0/1` を切り替えた。最初のVelocityからTreeで `DenseStrips.sgp` を選択し、右矢印で枝を開き、もう一度の右矢印で論理行に移り、Enterで前面化した。同じ行でF2を押して入力した仮名はEscで取り消し、再度F2から `Dense Strips Check` を確定した。Command＋Z／Shift＋Command＋Zでも文書名を保持した。Segment名を音楽編集の履歴と独立して管理する既存仕様と一致する。Save File後にTreeのVelocityをEnterで前面に戻し、別プロセスで `DenseStrips.sgp` を開くと改名済みのタイトルが復元された。[Treeキー操作の既存受入](wgui-08-03-2026-11-20.md) · [Segment名の保存規則](../../modules/project/src/document.cpp#L206)

保存した `DenseStrips.sgp` は全バイト一致し、SHA-256は `8f4f0a026bcbd225d164e730d0b2adb5a1457f6be583b2da1e038f7aadd31c4e`。入力SHA-256は `d46c63f98c6f44a86bb980f81c6dcdb5554fce8dc0fdab5eba82e8c1fbe3e7ef`。RIFFではSGPの `UNAM` と、Projectの `nnam` と `filh` を確認した。他の6本のSGPは入力と一致し、Projectファイル間の差は参照時刻。`name-riff.json` に比較を記録した。

通常のReskia描画ログで背景、行、枝線、開閉、外枠を確認した。比較領域では背景16,800画素、枝線2,496画素、開閉400画素、枠1,456画素、改名中の入力欄5,824画素が一致した。文書アイコンを含む選択行8,384画素のうち1,088画素に差があった。文字とアイコンの輪郭を含む差で、行の高さとクリック・キー操作の結果は一致した。手順と証拠は `check-project-tree.zsh`、`pixels.json`、`tree-{juce,reskia}/{edit,reopened}/`。

浮動・再ドック、挿入ガイド、ドラッグ像、有効／無効なWaveドロップ、前面やTransportの復帰は段階2の次の比較に引き継ぐ。改名中の文字入力は段階5の対象。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)

追試では浮動・再ドック、ドック先と幅調整のガイド、Waveの許可・禁止を比較した。TreeViewが生成する挿入位置の表示とドラッグ像の最終出力は台帳に残した。[再ドックとWave配置の追試](macos-reskia-tree-drag-2026-11-29.md)
