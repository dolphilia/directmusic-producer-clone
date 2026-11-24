# GUI-06D Helpと編集への復帰

2026-11-12（日本時間）。原版5.3.0.900で撮影したHelpメニュー、手前に重なる独立窓、左の目次と右の本文、初期状態のBack／Forwardを基準にした。macOS版のアプリに手順を組み込み、Segment、Container、ToolGraph、Script Designer、Message Window、AudioPath FileOutputを案内する。左のIndexは名前順、Searchは見出しと本文の検索。現在の閲覧履歴とスクロール位置は窓の開閉をまたいで保持する。[原版の開閉とスクリーンショット](../../legacy/windows/docs/analysis/original-gui/ui-14-help.md#開く閉じる操作)

| macOS Releaseでの操作 | 確認結果 |
| --- | --- |
| `Help > Contents` を開く | 編集中のScript Designerの手前に独立窓が開いた。左は閉じた目次とContents／Index／Search、右は開始ページと各手順へのリンク。BackとForwardは無効だった |
| 本文のSegmentとContainerを開き、Back／Forwardを使う | 左の該当項目と本文が連動した。BackでSegmentへ戻るとForwardが有効になり、ForwardでContainerが復帰した。本文からScript DesignerとMessage Windowも開いた |
| Index、Search、Hide／Show | IndexからToolGraphを開き、Searchで本文の `numbered copies` からAudioPath FileOutputに移動した。Hideで本文が広がり、Showで検索結果と本文が戻った |
| 未保存の編集と選択へ戻る | Script内で `Track Help probe` を入力して `probe` を選択したままHelpを開いた。Command+Wで閉じてクリックせずに入力すると、選択範囲だけが `resumed` に置き換わった。Helpを開き直すと直前の検索と本文が戻った。閉じるボタンでも同じScriptへ戻れた |
| Project保存 | Helpの開閉中は入力ファイルのSHA-256が一致した。復帰後にSave Projectを実行し、Scriptの `scsr` に編集結果を確認した。他の5文書は全バイト一致した |

MacのIndex、本文検索と履歴は、撮影された画面構成から定めた操作（I）。原版の追加確認にはF1の文脈連動、索引・検索・履歴の動作、印刷とフォント設定が残る。Debug／ReleaseのCTestは各141件成功。作業コピーと保存値の独立検査は `local/evidence/gui06d-help/` に保存した。[保存値の検査](../../local/evidence/gui06d-help/verify.py)
