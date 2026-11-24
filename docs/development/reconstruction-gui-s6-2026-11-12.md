# GUI-06D S6の失敗、保存の保全、復旧後の演奏

2026-11-12（日本時間）。S5の保存済みProjectと2本のWAVを作業コピーにし、外部参照 `Scene Arrangement.sgp` を一時的に別の試験フォルダーへ置いた。Scriptと埋め込みBird、未対応Toolを含む元のScene、既存のWAVを基準にして、失敗前後と復旧後を比較した。[S5の検証](reconstruction-gui-s5-2026-11-12.md)

## 失敗と取消し

| macOS Releaseでの操作 | 照合結果 |
| --- | --- |
| Sceneがない状態でProjectを開く | Project Treeの元の位置に `Scene Arrangement.sgp (Unavailable)` を表示。開くとファイル名と理由を確認できた。ScriptのRefreshとStartSceneにも参照ファイル名が出た |
| 欠落Sceneと不明なaliasを呼ぶ | StartSceneは5行目で外部ファイルの欠落を、MissingAliasは29行目で不明なaliasを報告した。先行した変数代入やBirdの起動は確定されず、DLS発音は0 frames。次のLogEarlyはCountを7から8へ更新し、独立したStartBird／StopBirdは発音と停止を確認できた |
| 参照の差し替えを取り消す | Add/Remove Filesの下書きでSceneを外し、代わりにPalette StudyをReference Runtimeへ入れた。Cancel後にSceneが元の位置に残り、Script Contentの保存バイトは一致した |
| 切り詰めたRIFFを開く | `RIFF chunk exceeds container` を表示し、閉じると同じProjectとScript Designerへ戻った |
| 既存WAVの置換と連番ファイルの衝突 | macOS保存パネルとアプリの `Replace WAV capture?` をそれぞれ取り消した。FileOutputで2本目だけが存在する場合はそのファイル名を出して収録開始を拒否した。元のWAV、置換試験用コピー、連番衝突用コピーは全バイト一致した。衝突した収録の1本目は作成されなかった |
| 未保存の編集を保つ | Source修正後に文書窓Closeとアプリ終了をそれぞれ取り消した。開いていた文書、編集したSource、未保存表示が維持された |
| Project本体の保存に失敗させる | Project本体のパスに一時的に同名のディレクトリを置くと `Replace output: Is a directory` が出た。保存済みScriptのSHA-256・更新時刻は一致し、画面には修正済みSourceと未保存表示が残った。元のProject本体を戻して再度Save Projectを実行すると保存できた |

通常のSave Projectも、GUID更新で使っていた一括保存の処理を通すようにした。変更文書とProjectを一時ファイルへ書き、子の旧ファイルを保管してから置換する。途中で失敗した場合は子の置換を逆順で戻し、再試行できる状態を保持する。既存の `project_session` に、2つの子が編集中の状態で親ディレクトリが存在しない場合と、Project本体を置換できない場合の両方を加えた。修正前は子ファイルの比較が失敗し、修正後は保存値・編集中の状態と再試行を確認した。[修正前の失敗](../../local/evidence/gui06d-s6/regression-before.log) · [一括保存の実装](../../modules/project/src/session.cpp)

## 復旧と再収録

Sceneを元の相対位置へ戻すと、同じプロセスのRefreshとStartSceneで解決できた。保存済みの修正ルーチンは `Alias recovered 7` を表示し、SceneのScript Trackは384、768 ticksの2件を配送した。別のReleaseプロセスではSceneが通常のTree項目に戻った。同じ修正ルーチン、外部SceneのPrimary、埋め込みBirdの試聴と個別停止を確認した。

無変更でSave Projectを実行しても、Sceneの全バイトが元と一致し、PChannel 2の未対応ToolのGUID・データ・割当を保持した。Scriptの変更は `scsr` の修正したルーチンのみ。JAZPはScriptの `filh` にあるサイズと更新時刻が変わり、Sceneの参照と識別子を保持した。

復旧後の直接音とSend先のWAVは各271,360 frames。発音開始は両方30,720 framesで、そこから96,000 framesはS5の対応するWAVと全バイト一致した。前後は無音。SceneのCore Audio callbackはDLS 36,000 framesで、Traceは演奏開始から12,000／24,000 frames。Lyricは0／768 ticksの2件を確認した。[独立検査](../../local/evidence/gui06d-s6/verify.py) · [RIFFと音声の数値](../../local/evidence/gui06d-s6/verified.json)

実Core MIDIの仮想入出力の22項目をReleaseのprobeで再確認した。入出力の切断・再接続は各2回、残留鍵・切断後と最終停止後のpeak・各queueのdropは0。Debug／ReleaseのCTestは各141件、core ASan／UBSanは140件成功。物理MIDI機器と音響録音・聴取は対応する工程に残る。[Core MIDIの検証](../../local/evidence/gui06d-s6/core-midi/probe.json) · [機器確認の範囲](reconstruction-r3-core-midi-2026-11-11.md)
