# Script Sourceの日本語入力と横スクロール

`Script Audition Proof.pro` を各試行に複製し、AppKit窓のScript Designerから `Scene Controller.spp` を編集した。2倍・英語1280 ptで、JUCE描画とReskiaからAppKitバッキングへ描く方式を比較した。基準は署名済みZIPから展開した実行ファイル `4f03a622492cb347e86be6f8586fd212f7f3030c7f00f247045192e34c51e91d`。手順、候補と入力のハッシュ、ログと画像は外部ディスクの `scratch/reskia-script-input.StpYiW/` に保存した。[前回の展開候補](macos-reskia-save-scroll-backing-2026-11-29.md) · [Script Sourceの既存比較](macos-reskia-script-text-2026-11-29.md)

## 横スクロールとクリップボード

Script末尾に341文字のコメントを追加し、Command＋左／右で同じ行の先頭と末尾へ移動した。末尾の `TAILEND!` をShift＋左で選択し、Command＋Cでシステムのクリップボードにコピーしてから、行末へ移動してCommand＋Vで複製した。挿入前後の文字と行末の座標は、ソース本体とAXの選択範囲から照合した。試験後に元のクリップボードと入力ソースへ復元した。試験用の選択文字・画像・座標は各ケースの `selected-copy.txt`、`*.png`、`*.caret.txt` にある。

## 未確定IME文字とUndo

コピー済みの行末でmacOSの日本語ローマ字入力に切り替え、`nihongo` とSpaceを送り、候補一覧と変換中表示を確認した。850 ms待ち、Escを2回送ると画面の「にほんご」が消えた。基準候補の両方式では、Sourceにフォーカスがある状態からUndoを行うと、取り消した「にほんご」が戻った。

診断候補で通知と文字数を計測した。候補表示中に450 msの自動反映が複数回起動した。EscではJUCEから長さゼロの下線範囲を受け取り、編集バッファは変換前の長さに戻った。その後のUndoでJUCEのテキスト欄の履歴から仮名が再挿入され、自動反映を通って文書に入った。計測結果は `live/trace-direct/edit/runtime.log` に保存した。

Script SourceはJUCEの一時下線の有効範囲から変換状態を判定し、編集中のバッファの文書への反映を確定・取消しまで保留する。SourceにフォーカスがあるときのショートカットとコンテキストメニューのUndo／Redoを、確定済みの変更を持つ文書の履歴に接続した。候補一覧と編集中の下線は既存のJUCE入力とReskia描画を利用する。[Sourceの変換状態と履歴](../../apps/desktop/src/editors/ScriptEditor.cpp#L187) · [アプリの履歴コマンド](../../apps/desktop/src/Main.cpp#L3692)

## 展開候補の再試験

通常構成とReskia構成のarm64 ReleaseでCTestは各159件成功。署名を検証した `history.zip` のSHA-256は `395fecf2c30cb271302b44a9e3a97d9452b006163cc150e83e3ccafe33be2e3f`、展開した実行ファイルは `229323e1b2689105f1a9503f7e701358c373ab6e64ce78dca6014399980b359d`。ベースは `d9ecc76d24957baf4ba44a608b47870a14746811` で、ビルド時のソースと入力8ファイルを `source.sha256`、`input.sha256` に記録した。元の `Scene Controller.spp` は `592b0a708c80d313680417528548d833e1853288b624614a5202904b88581e14`。

- 横スクロールでは、AXで測ったキャレット直前の文字の矩形が行頭で `(245,733,7,13)`、行末で `(871,746,7,13)` pt。行頭から行末に戻すと両方式で元の位置に一致した。貼り付け後は `(870,746,8,13)` ptで一致した。
- 変換中の「にほんご」の矩形は `(825,746,53,13)`、macOS候補一覧は `(855,460,244,280)` ptで一致した。白い本文、選択色、変換下線と候補の重ね順を画面で比較した。両方式の文字の濃さ、輪郭、候補窓の半透明部分には画素差があった。候補窓を同じ矩形で採取した場合の最大RGB成分差は5だった。
- Escで取り消した後、SourceでCommand＋Zを押すと直近の貼り付けが取り消され、仮名は戻らなかった。再変換した「日本語」をReturnで確定し、Command＋Zで変換前へ戻り、Sourceの右クリックメニューのRedoをクリックして復元した。確定済みの保存ファイルは両方式で全バイト一致し、SHA-256は `bdc1d52366586fce22c783b40565c324671c488c4e5868ebde1240a454bd4c48`。別プロセスでも「日本語」を含むコメントを読み込んだ。RIFFのSourceチャンク以外は各保存点で入力と一致した。
- Reskia試行の編集、別起動、再生にAppKitバッキングのReskia出力が記録され、描画失敗・復旧ログはなかった。右クリックのRedoは `popup.png` と `popup-items.txt`、候補一覧と取消し・確定は `edit/{marked,candidates,cancelled,committed}.png`、復元は `reopened/reopened.ax.txt` を参照。
- 実機ではツールバーのPlay From Startから、48 kHzのCore Audioで両方式のScript呼び出し3件、試験素材に含む意図的な欠落別名のエラー1件、`Track verified 8`、DLSの36,000フレーム、レンダー期限超過・外部コールバック欠落各0件を確認した。オフライン0〜512 tickのWAVは両方式と前回の試験で一致した。SHA-256は `1c72befdc77d08857b74d0e57fefd38846cbeb85362e105547f6bfbbb40f89f8`。

再試験は外部ディスクの `live/input-check.zsh` で `PRODUCER_TEST_APP_FILE` に `history.app.path` を指定して、`history` の `legacy` と `direct` それぞれで `edit`、`reopened` を実行する。各モードはAppKitの窓を使い、共通部品、エディター描画、AppKitへの直接提示を一緒に切り替える。範囲撮影とキー入力にはmacOSの画面収録とアクセシビリティが必要。操作と保存の照合は `history-input-results.txt`、画像比較は `history-pixels.txt`、音声は `history-playback.txt` と各試行の `audio/` にある。
