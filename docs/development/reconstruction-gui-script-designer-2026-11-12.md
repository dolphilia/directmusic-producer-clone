# GUI-06D Script DesignerとMessage Window

2026-11-12（日本時間）。原版同梱Help（D）を基に、左のSource、右上のRoutinesとRefresh、右下のVariablesのName／ValueとReinitializeを揃えた。Scriptを開く入口は原版のNew Filesの撮影（O）、3ペイン・Script Properties・Message Windowの細部はHelp図を参照した。[UI10の調査とHelp図](../../legacy/windows/docs/analysis/original-gui/ui-10-script-designer.md)

## 操作と実行

- Routinesはダブルクリック、一覧にフォーカスがあるときのCtrl+R、右クリックの `Call Routine(s)` で実行する。複数選択では一覧順に呼び、各ルーチンを個別に評価する。変数のValue列、Ctrl+E、右クリックから値を編集できる。初回呼出しは必要に応じて初期化し、Reinitializeは実行中の変数を消して未初期化に戻す。次の呼出しでSourceの初期値を評価する。
- Sourceの変更を文書に反映するとルーチンを再構築する。Refreshは現在の参照を解決し直す。認識できる構文エラーで一覧を空にし、対応外のVBScript構文を含むルーチンは一覧で区別する。Script／Infoの浮動Propertiesに名前・言語・ロード設定と識別情報を表示する。ロード設定は文書のフラグとして保存する。
- `Add-Ins > Message Window` は手動実行とScript TrackのTrace、参照エラー、構文エラーを共通の一覧に表示する。Script Trackの行には時刻を添える。Macの診断は例外の行番号と説明を表示する。一覧は現在のProjectの最大512件を保持し、窓を閉じて開き直しても選択とメッセージが戻る。Clearで一覧を消去できる。

## Releaseでの照合

macOS 15.6.1のReleaseアプリで、ToolGraphの検証用Projectを複製した。外部Segment `Scene` と埋め込みSegment `Bird`、DLS参照 `Samples` を持つScriptにTrace用ルーチンを加え、Sceneに384、576、768 ticksのScript Trackイベントを配置した。[入力生成](../../local/evidence/gui06d-script-designer/fixture.cpp) · [元のToolGraph検証](reconstruction-gui-toolgraph-2026-11-12.md)

| 操作 | 照合結果 |
| --- | --- |
| ルーチン・変数・再初期化 | Countを7から31へ変更し、Ctrl+RでLogEarlyを実行して32を確認した。LogLateを先に選択し、LogEarlyを追加した複数選択を右クリックから実行した。ログにはLogEarly、LogLateの順で新しいCountが出た。Reinitializeで表が空になり、次のLogEarlyで初期値7から8になった。Value列からも編集を開き、取り消せた |
| Message Windowの開閉と構文エラー | Add-Insから開き、Trace行を選択した。開き直すと同じ行が青で選択されていた。Sourceの40行目で式を途中まで入力すると、Routinesは空になり、CallとInitializeが無効になった。Message Windowに `Line 40: Expected an expression` を確認した。式の修正とRefreshで一覧が復帰した |
| 手動試聴とScript Track | MissingAliasは29行目を表示し、手動のCountは7を保持した。StartSceneとStartBirdを続けて呼び、PrimaryとSecondaryの同時発音をCore Audio callbackで確認した。Trackは384 ticksで `Track early 8`、576 ticksで欠落aliasの29行目、768 ticksで `Track verified 8` を表示した。Trackの変数は独立し、失敗したルーチンの代入が次のTraceに残らなかった。最初と最後のTraceの出力間隔は48 kHzで12,000 framesだった |
| Designerを閉じた再演奏 | Segmentから再演奏すると同じ3件が追加され、手動実行の行と一緒にAdd-Insから確認できた。Clearで一覧を空にした |
| 別起動と演奏 | 保存したSourceとLoad all contentのチェックを別のReleaseプロセスで確認した。LogLateの手動呼出しで `Track verified 7`、Sceneの再演奏で3件のTrack診断を確認した。埋め込みBirdを試聴して個別停止した。Message WindowのCommand+WでDesignerに戻れた |

保存後のDMSCは `scsr` と `schd` が変更され、ContainerとGUIDを含む他のチャンクは一致した。JAZPの変更はScriptのファイルサイズと更新時刻。両Segment、DLS、Standalone ContainerとToolGraphの5ファイルはSHA-256が一致した。初回プロセスのScript Trackは6件中エラー2件、別起動は3件中1件。どちらも意図した欠落aliasで、配送・ルーティング欠落は0件だった。別起動のDLSは277,664 frames、Secondaryの音源は241,664 framesをcallbackで確認した。音響録音・聴取はR0-04に残る。[独立RIFF・callback照合](../../local/evidence/gui06d-script-designer/verify.py) · [照合結果](../../local/evidence/gui06d-script-designer/verified.json)

Debug／ReleaseのCTestは各141件、core ASan／UBSanは140件成功した。既存の `script_session` に再初期化の状態と、構文エラーと対応外構文の区別を追加した。実行範囲は対応するVBScriptの構文と演奏操作。Windows実機でのDesignerと診断表示は原版側の追試に残る。次はHelpの独立窓と編集への復帰を確認し、S5・S6を同じProjectで通す。

### 再表示の挙動の更新（UIF-07-259）

上記の履歴と選択の復元は2026-11-12の比較候補の挙動。後の原版実機記録を照合し、Message Windowを閉じるとその時点の一覧を消去するよう変更した。同じ位置と寸法、新たに非表示中に届く行、明示的なClearをReleaseで確認した。[現行の再表示とProject終了の照合](ui-fidelity-uif-07-259-2026-11-18.md)
