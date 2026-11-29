# W98-18 Script・Message Window

2026-11-29 JST。UTMのWindows 98 SE - Producer Trial、DirectMusic Producer 5.3.0.900、800×600 px、16ビット、96 DPI。Project Tree、Standard Toolbar、Transport Controls、Status Barを使用。独立した `C:\W98\W9818\QuickStart\` の初期5ファイルはCDの入力に一致。Script1.sppはこのProjectで作成し、既定のAudioVBScriptを使った。Timelineの試行はheartland、4/4、137 BPM、約96 px／小節。[入力SHA-256](../../local/evidence/win98-producer-screenshots/W98-18/2026-11-29/quickstart-guest-before.sha256)

| 図ID | 操作と観測 |
| --- | --- |
| W98-18-010〜016 | File → NewでScriptを作成。Add-Ins → Message Windowを開き、独立窓を下へドラッグしてSourceとRoutinesを見える状態にした。括弧なしの `Sub Manual18` と `Sub Timeline18` を書き、各本文でTrace。Refreshで2件が出現した。Manual18のダブルクリックで `<0001> MANUAL 18`。 |
| W98-18-017〜023、090、092 | `Dim CueValue` と代入を加え、Refresh直後はEmpty。Manual18で18、ログ0002。ReinitializeでEmpty。先頭に `!!` を置きRefreshするとRoutineと変数が消え、Message Windowに行1、列1、Invalid character、エラーコード0x88781223。窓を横に広げて全文を確認。先頭行を削除してRefreshすると2件が戻り、再実行でログ0004。 |
| W98-18-030〜036、091 | heartlandへScript Trackを追加し、小節2に新規イベント。既定はBefore Time Stamp、候補からScript1とTimeline18を選び、At Time Stampを確定。コンテキストにCall Routine(s)とCtrl+R。メニューを座標で選ぶ初回の操作後にイベントが消えたため、再挿入して保存し、キーで再試行した。 |
| W98-18-037〜040 | 選択中のTimeline18でCtrl+Rを押すとログ0005。Play From Start後に小節2を通過するとログ0006が増え、Stop ImmediatelyでPlayボタンが復帰した。Script Designerへ戻っても、Variables欄の表示は手動で設定した18だった。 |
| W98-18-041〜044 | Projectを閉じ、Producerを終了して別のプロセスで起動。同じProjectを開くと小節2にTimeline18が復元した。新しいMessage Windowは空で、先頭再生後に `<0001> TIMELINE 18` が出た。 |

確認範囲は手動実行、構文診断、Timeline配送のメッセージ、別起動の復元。音声収録は行っていない。W98-12では括弧付きの宣言を含む別のソースがAudioVBScriptで一覧に出ずVBScriptで表示された。W98-18では上記の括弧なしの宣言でAudioVBScriptが動き、Timeline配送を確認できた。[W98-12の実施記録](windows-98-producer-w98-12-2026-11-29.md) · [保存SHA-256](../../local/evidence/win98-producer-screenshots/W98-18/2026-11-29/saved-files.sha256)

## macOSで比較する箇所

WGUI-16とScript DesignerではSource、Routines、Variables、Message Windowの選択とフォーカスが連動する範囲を比べる。正しい入力でRoutineが増え、構文エラー時に一覧が空になり、診断の行列番号で修正箇所を特定できることを確認する。Timelineの候補の依存と時刻欄、手動と実演奏で別の行が増えること、保存した文書から再配送できることを照合する。[WGUI-16](../plans/macos-windows-gui-followup-9ceedcdd-plan.md#wgui-16-trigger-script-parameter) · [MacのScript DesignerとMessage Window](reconstruction-gui-script-designer-2026-11-12.md)

## 証拠と次の操作

原図29点、詳細3点。作業先は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/W98-18/2026-11-29/`。保管先はCT2000X8の `archive/2026-11-29/scratch/win98-producer-screenshots/W98-18/2026-11-29/`。サイズとSHA-256を照合した。[図索引](../../local/evidence/win98-producer-screenshots/W98-18/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-18/2026-11-29/archive.sha256)

次はW98-19。独立した `C:\W98\W9819\QuickStart\QuickStart.pro` でheartlandと試聴する別文書を開き、停止時のTransportと空のSecondary枠を採る。
