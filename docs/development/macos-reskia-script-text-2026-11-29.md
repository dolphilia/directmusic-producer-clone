# Script Sourceの複数行入力をReskiaで描画

2026-11-29。Script SourceにPropertiesと同じReskia描画切替を適用した。等幅文字、行位置と選択、キャレット、スクロールする子ビューを既存の複数行入力の配置で描く。本文の解釈、確定と診断、文書履歴は既存の処理を使う。[描画の接続](../../apps/desktop/src/editors/ScriptEditor.cpp#L201) · [前回のScript受入](macos-reskia-script-designer-2026-11-29.md)

通常構成とReskia構成のarm64 Releaseで、CTestは各159件成功した。署名済み候補の実行ファイルのSHA-256は `c64cf8f978b603b9b506cabd3b686f729db6200525eb026fdc43a23b5c6313f8`。ベースは `d9ecc76d24957baf4ba44a608b47870a14746811`。同じ候補を英語1280 pt、Retina 2倍のAppKit窓で起動し、`PRODUCER_RESKIA_CONTROLS=0/1` で比較した。証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-script-text.jg9yIM/` にある。

## 複数行の編集とスクロール

`Script Audition Proof.pro` の別コピーを開き、Script Designerの `Scene Controller.spp` を通常操作で編集した。Command＋矢印とShiftで3行目の `Count = 7` を選択し、構文が未完の状態を作った。Message Windowの診断は両方式とも `Line 3: Expected an expression`。Message Windowを閉じたときのフォーカスはScript Routinesへ戻った。3行目を `Count = 11` に直し、Undoで構文エラー、Redoで修正済み状態に戻した。書き出したScriptは両方式で全バイト一致し、元の文書との差はSource内のその1箇所に収まった。別プロセスで初期値11と、LogEarlyの実行で12になることを確認した。保存SHA-256は `4d65973c2e9261483608a573d02d0bc265e146f35304405dc12b4b4c4812dc79`。

別コピーでReturnと文字キーを使い、末尾に25行のコメントを追加した。Command＋↑／↓で先頭と末尾を往復し、縦スクロールバーのつまみ、末尾の行とカーソル、隣のルーチン表との境界を画面で照合した。末尾から先頭までShift選択した内容1,425バイトは両方式で一致した。文書を破棄して閉じた後、Project内の全ファイルは入力と全バイト一致した。証拠は `script-{juce,reskia}-scroll/edit/` の画像、AX、選択文字列と `scroll.zsh`。通常Reskia試験と再起動のログに `Text editor content: Reskia CPU raster` があり、描画面失敗は記録されていない。

## 実機再生と範囲WAV

Play From Startで両方式とも48 kHzのCore Audio callbackにDLS 36,000 framesがあり、Script呼出し3件、素材の欠落aliasによる意図したエラー1件、Scriptとルーティングの欠落0件を確認した。最後の通知は768 tickの `Track verified 12`、自然終了後のpeakは0。オフラインは0〜512 tickの48 kHz、16-bit、ステレオ16,000 framesを出力し、全バイト一致した。SHA-256は `1c72befdc77d08857b74d0e57fefd38846cbeb85362e105547f6bfbbb40f89f8`。数値は `verified.json`、WAVとログは `script-{juce,reskia}/offline/` にある。

Script SourceのIME変換、クリップボードと横スクロールの追加状態、最終提示は継続項目。次はHelpの索引・検索欄とTreeの改名欄を移し、空の表示、入力結果、確定・取消しと元の画面への復帰を照合する。[台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
