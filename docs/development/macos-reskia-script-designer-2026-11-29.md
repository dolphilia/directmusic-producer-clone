# Script DesignerとMessage Windowの描画

段階3で、ルーチン行、変数表の背景・行・セル、各ペインのラベルとMessage Windowの背景・ラベル・診断行をReskia切替に接続した。見出し・ボタン・変数ダイアログは共通のクラシック部品を使い、右クリックメニューはアプリのLookAndFeelを使う。Sourceの入力、ルーチンの呼び出しと診断の処理、行の選択、フォーカス復帰は従来の処理を使った。[Script Designer](../../apps/desktop/src/editors/ScriptEditor.cpp) · [Message Window](../../apps/desktop/src/editors/ScriptMessageWindow.cpp)

通常構成とReskia構成でarm64 Releaseをビルドし、両方でCTest 159件が成功した。署名済み比較候補の実行ファイルSHA-256は `1070a75263684ca7d88b46299d850936ac63586b3a0f7d0757cd709861c38e09`。同じ候補を英語・1280 pt・Retina 2倍のAppKitメイン窓で起動し、個別に複製した `Script Audition Proof.pro` を開いた。Message WindowのタイトルバーはmacOS標準。候補、入力のハッシュ、操作スクリプトと画像・ログは外部ディスクの `scratch/reskia-script.h3Dd5n/` に保存した。[試験素材](../../local/evidence/gui06d-script-designer/input/) · [既存の比較基準](reconstruction-gui-script-designer-2026-11-12.md)

## 通常操作と保存

- InitializeでCountが7になった。値を31に確定し、47への変更はCancelで破棄した。LogEarlyをキーボードで呼び出すと変数表が32、Message Windowが `Track early 32` になった。別プロセスではルーチンの右クリックメニューをEscで取り消し、開き直してDown・Returnで呼び出した。表示されたCountは保存済みSourceの11から12に進んだ。
- Sourceの3行目を `Count =` に変更するとルーチン一覧が空になり、Initializeが無効になった。Message Windowは `Line 3: Expected an expression` を表示した。閉じた後、Sourceの3行目を通常の編集キーで `Count = 11` に修正した。ルーチン一覧は復帰し、Undoで構文エラー、Redoで修正済み状態に戻った。
- 保存した `Scene Controller.spp` は両描画で全バイト一致した。独立したRIFF読み出しで、Countの初期値だけが変わり、Container・GUID・ローダー設定は一致することを確認した。別起動でSource、初期値11、LogEarlyの結果12を復元し、Clearで診断を消去した。Reskia試験ではCommand＋W後のフォーカスがScript Routinesに戻ることをアクセシビリティで確認した。

通常ログでルーチン行、変数の背景・行・セルと見出し、Message Windowの背景・ラベル・行、変数ダイアログと右クリックメニューのReskia CPUラスタを確認した。ルーチンの選択色4,080画素、診断行の背景6,384画素、見出しの罫線1,280画素は一致した。診断文の文字の輪郭には差があった。画素範囲と操作記録は `pixels.json`、`script-{juce,reskia}/{edit,reopened,popup}/` にある。

## 音声

通常のPlay From Startでは両条件ともDLSのCore Audio出力を36,000フレーム観測した。384、576、768 tickの診断を順番に表示し、最後は `Track verified 12`。エラー1件は入力素材で意図した欠落alias。Scriptとルーティングのdropは0で、終了後の出力は無音になった。

オフライン書き出しは欠落aliasを含む全区間でエラーを報告した。欠落イベントより前の0〜512 tickを別に書き出し、48 kHz・16-bitステレオ16,000フレームのWAVが全バイト一致することを確認した。SHA-256は `1c72befdc77d08857b74d0e57fefd38846cbeb85362e105547f6bfbbb40f89f8`。拒否した全区間のログ、範囲書き出しとRIFF検証は `rejected-script-export/`、`offline/`、`verified.json` にある。

複数行Sourceの文字・選択・キャレット、空の一覧とスクロールバーの追加状態、Message Windowの最終合成は台帳に残す。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
