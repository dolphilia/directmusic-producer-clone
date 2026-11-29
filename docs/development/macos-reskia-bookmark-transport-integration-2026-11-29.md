# 展開候補でのBookmarkと再生設定の統合試験

前回と同じ署名済みarm64展開候補を使った。実行ファイルのSHA-256は `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。両Release構成のCTest各159件と強制失敗・復帰は同じ候補の先行結果を引き継いだ。AppKit窓を両方式で使い、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_APPKIT_RESKIA_FRAME` を旧方式で0、Reskiaで1にした。証拠のルートは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-bookmark-integration.1nPMdL/`。[同じ候補の構築と復帰試験](macos-reskia-auxiliary-integration-2026-11-29.md#secondaryの枠数入力と12枠の操作)

## Bookmarkの入力・更新・削除

英語1280 pt・2倍で `Secondary Slots.pro` の別コピーを開いた。Bookmark一覧でPrepared Cuesを呼び出し、Add Bookmarkを表示した。初期の `Host` を全選択してCommand＋Cでコピーし、クリップボードと一致した。仮入力をEscで破棄して入力の全ハッシュを維持した。開き直して `Classic Bookmark` を入力し、左矢印とShift＋左矢印で末尾の `k` の直前の `r` を選択した。右矢印でキャレットに戻し、Returnで確定した。登録のUndo／Redoと保存は両方式で一致した。

Classic Bookmarkの4枠を5枠に増やし、右クリックのUpdate Bookmark with Current Settingsで保存した。Undoで4枠、Redoで5枠が登録され、別プロセスで呼び出すと5枠と1枠目のCue Aを復元した。一件を削除した後、Remove All BookmarksでReturnを押すと取り消され、元の一件を保持した。Remove Allボタンで確定すると一覧が無効になり、Undo／Redoで一件と空を往復した。登録、更新、削除、取消し、履歴の10段階でProjectの保存結果は両方式で全バイト一致した。独立RIFF読取で登録名、枠数、PrimaryとSecondaryの参照先を照合し、Project以外の素材を保持した。

入力のProjectはSHA-256 `3d204e53303a8bf434900518caf8a007bda505e3182bd5fa2aee0a9d3bd65010`。Classic Bookmarkの追加後は `9c0723397cf99a149f53cc93998505648bb1c13a36c0dfe61ab91db2b7b756fd`、5枠の更新後は `1059d53d8cc82b94a405b42c617724af720847bf40d1b53ab78e3abfda674a44`。保存段階ごとのハッシュは `bookmarks-verified.json` と `verify-integrated-bookmarks.py`。

Add Bookmarkの入力欄は両方式で `(545,430,280,22)` pt。文字の選択とキャレットを含む比較領域24,640画素では、1文字選択中に1,445画素、キャレット表示時に1,385画素が異なった。位置と範囲は一致し、差は文字輪郭とその周辺にあった。更新メニューの上縁の1,800画素は一致した。通常ログで名前欄の背景と輪郭、アラートの本文、一覧の独立したAppKitの表示経路、更新メニューの背景と項目を確認した。証拠は `candidate-bookmark-{direct,legacy}/{edit,manage}/`、`native-case.zsh` と `pixels/bookmark-*.json`。[Bookmarkの先行試験](macos-reskia-bookmarks-2026-11-29.md) · [共通入力欄の実装](macos-reskia-alert-text-2026-11-29.md#add-bookmark)

## Bookmarkの参照切れと再割当

Cue Aを含まない試験素材のコピーをローカルの作業域で開き、Cue BをTreeから一度開いて候補に加えた。Prepared Cuesの1枠目は開始できず、TreeでCue Aの参照切れが表示された。2枠目のChimeを保持したまま、1枠目を候補リストでCue Bに変更し、更新メニューから保存した。別起動でCue Bを復元し、独立RIFF読取で1枠目のGUIDだけが置き換わり、Host、Chime、枠数、各枠の設定が維持されたことを確認した。両方式の保存Projectは全バイト一致し、SHA-256は `188bc3b03b5f10b26f136ca23384a61b274b0977f778d3f4af53c53c21eb0e35`。Cue A以外の素材は入力ハッシュを維持した。通常ログで独立した選択リストと更新メニューのAppKitへの出力を確認した。証拠は `verified-missing-{direct,legacy}/{edit,reopened}/` と `missing-actions.zsh`。

Host再生中にCue Bを開始し、48 kHz・512フレームの実機Core AudioでWaveを確認した。両方式で期限超過・外部コールバック欠落は0件、停止後の最終ピークは0だった。停止までのWaveフレームはReskiaが21,760、JUCEが15,616で、発音してから停止を押すまでの時間に応じて異なる。各 `edit/{active,stopped}.state.json` を参照する。

別プロセスで再割当済みのProjectからCue Bを開き、Export Audioで0〜30,720 tickを書き出した。両方式と先行出力は全バイト一致し、SHA-256は `ffcec9b994066538215185843d2c50180e42819ffa27659ac55bd2a7c9a844da`。macOSの保存パネルで試験用フォルダーを指定し、Projectの入力ハッシュを維持した。証拠は `verified-missing-{direct,legacy}/export/` と `cue-b-export-actions.zsh`。

## Transport Options

先行の `Count Study.pro` を英語1280 pt・2倍で開いた。MetronomeのBeat One Velocityは87への変更を取り消すと初期値に戻り、確定後の別起動では87を表示した。Alternate Tempoの115%はCancelの後に初期値へ戻った。MIDI／Performanceの発音上限を64から32へ仮変更し、AdvancedのEcho MIDI Inputの行1で上スピンを押すと下スピンが有効になった。Echoを閉じると親の32を保持した。親で取り消すと64に戻った。Audio OutputにはSystem Default、EV2785、MacBook Proのスピーカーが表示され、EscでSystem Defaultを維持した。TransitionではCustomのスピンが無効だった。両方式で比較したダイアログのAX値と矩形は一致した。

通常ログに再生設定の背景、ラベル、グループ枠、入力欄とポップアップのReskiaからAppKitへの出力が記録された。入力ProjectのSHA-256は `e80b914e25e99d99ddefef4e7da7806fa2647c4aaa4363e2124011c657102440`。子文書とProjectを保持した。証拠は `verified-options-{direct,legacy}/{edit,reopened}/` と `transport-actions.zsh`。[再生設定の先行受入](macos-reskia-transport-options-2026-11-29.md)

120 BPMのTempo Trackを追加済みの先行素材を別に使い、115の全選択、キャレット、Esc、スピンとReturnによる確定を実機で再試験した。100%で120 BPM、115%で138 BPMとなり、別プロセスでも138 BPMを確認した。48 kHzの実機Core AudioでDLSが発音し、両方式で期限超過・外部コールバック欠落は0件だった。証拠は `tempo-playback.zsh` と `candidate-{direct,legacy}/{edit,reopened}/audio-*.json`。[Tempo Track付き素材の来歴](macos-reskia-inset-input-2026-11-29.md#比較候補とtempo-track)

## DLS試聴先

`S3 Study.pro` を英語1280 pt・2倍で開いた。1 Hzを入力して確定すると、8000〜384000 Hzの整数値を求めるアプリ内警告が表示された。閉じると内蔵試聴先を維持した。再度開いて名前に `Fixture 44.1k`、再生レートに44100を入力し、DLS supportをLevel 2に変更して確定した。編集を開き直して48000を入力し、取消し後と別起動で44100 HzとLevel 2を確認した。無効値警告、確定前と取消し後のAX値・矩形は両方式で一致した。警告、ラベル、文字入力、レベルのポップアップのReskiaからAppKitへの出力を通常ログで確認した。入力ProjectのSHA-256は `a7fc6e9acbd3e6b7436051fe76b83928824a9f9e78aae90a7732feb524ec50af`。

保存後の別プロセスで `S3 Collection.dlp` → Conditional Collection → Instruments → Conditional Instrumentを開き、C4をクリックした。44.1 kHzの試聴先では条件不成立1件、実機コールバックでDLSフレームとピークは0。選択リストからMac Software Synthesizerに戻すと条件成立1件となり、同じ鍵盤で両方式ともDLSフレームが24,719増えた。48 kHzの実機Core Audioでレンダー期限超過・外部コールバック欠落は0件だった。両方式のProjectと素材のハッシュは維持された。証拠は `verified-dls-{direct,legacy}/{edit,reopened,audition}/` のAX、画像、`keyboard-*.state.json` と試験前後のハッシュ。試聴スクリプト全体は非ゼロで終了したため、操作結果と描画ログを個別に照合した。[DLS Conditionsの実機基準](reconstruction-gui-dls-conditions-2026-11-12.md)

## 候補別の通常描画

先行の通常5実行に今回の12実行を加えた。合計17実行で描画名80種類を確認し、この範囲の通常ログで暗黙のJUCE描画・合成は0件だった。入力、一時メニュー、付属アラート、DLS鍵盤のAppKitへの出力を含む。台帳の全対象面の確認は継続する。ケース別ログと描画先は `covered-routes.json`、集計は `coverage.py`。アプリのソースに変更は加えていない。
