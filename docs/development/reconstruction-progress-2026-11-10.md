# Mac先行再構築の実装・検証記録

開始：2026-11-10／更新：2026-11-11（日本時間）。

対象：[R0〜R7の実施計画](../plans/directmusic-producer-macos-reconstruction-plan.md)。計画全体は継続中。以下はMac上で確認した範囲であり、Windows版・原版の新たな動的比較ではない。

## R0の到達点

| 作業 | 実装と結果 | 残る確認 |
| --- | --- | --- |
| R0-01 | [初期仕様](../architecture/producer-reconstruction-spec.md)にFrame・Project・Segment・Sequence・Transportの根拠、推定、操作・保存・発音規則を記録 | 各editorの詳細は該当段階で増補 |
| R0-02 | JUCE 9.0.5をcommit `d60b7a78030661574a615b586d9325ba7a7fa7dd`へ固定。Debug／Releaseで`.app`をコンパイルし、表示・終了を確認 | macOS 14実機、配布・署名はR7 |
| R0-03 | RIFF、UTF-16LE、GUID、JAZP参照の読み書き・解決、無変更往復、未知chunk・padding保持、破損・保存失敗時の保護を実装。旧入力3件のhashは参照基準と一致 | Windows絶対パスの明示的再指定UI・sidecarは後続 |
| R0-04 | オフライン発音、DLSのPCM読み取り、Core Audio出力コールバック上の合成音・Stop・再開を確認 | 物理出力の聴取・録音／loopback照合は未実施。実音の最終受入は未完了 |

R0-04を全て完了したとは扱わず、独立して進められるR1のUI・文書管理を先行している。

実行環境：macOS 15.6.1（24G90）、arm64、Apple Clang 17.0.0、CMake 4.0.1、Ninja 1.13.1。共有presetのdeployment target 14.0は設定値であり、macOS 14での動作実績ではない。

## データ・音声の自動検査

Debug／ReleaseでそれぞれCTest **16件成功、失敗0件**。

JUCEを除外したcore-only構成でも、同じ16件の成功を確認した。

- RIFF：旧JAZP／DMSG／DLSの全bytes往復、独立した未知chunk・非ゼロpadding、切断・過大size・深すぎるnest。
- 文字・識別子：日本語とsurrogate pair、UTF-8／UTF-16不正、16byte GUID。
- 音楽：Tempo境界とsample変換、Sequenceの読み書き、DLS Regionのloop上書きとPCM。
- 文書：Undo／Redo、安全な保存と失敗時のcheckpoint保持、日本語のファイル名。
- Project：参照metadataと未知情報の保持、Windows区切りの相対パス、明示的な絶対パス対応、複数文書、同名文書の衝突回避、欠落参照の保持、保存失敗後の再試行。
- 音声：時刻・音高・再開の決定性、Stop／Panic、DLSのone-shot終了。

旧試験を単に実行件数へ換算したものではなく、新しいOS非依存の実装を対象にした検査である。旧入力は読み取り専用で参照し、書き込みは一時ディレクトリへ行う。

Core Audioのprobe結果は次のとおり。音声は実際のデバイスcallbackで生成している。数値は聴感やスピーカーから出た音の録音を証明しない。

| 項目 | Debug | Release |
| --- | --- | --- |
| 出力デバイス | MacBook Proのスピーカー | 同左 |
| sample rate | 44,100 Hz | 44,100 Hz |
| callbacks／frames | 220／112,640 | 220／112,640 |
| 最初の発音frame数 | 17,198 | 19,872 |
| 再開後を含む発音frame数 | 39,118 | 42,304 |
| peak | 0.10169449 | 0.10169449 |
| 2回のStop後の最終block peak | いずれも0 | いずれも0 |
| device error | なし | なし |

timerによるPlay／Stop要求の時刻でframe数は変動する。オフラインのsample位置検査とは別の試験である。48 kHz／256 frames・10分負荷のR3目標は未測定。

## R1で確認した制作経路

Macの実アプリを操作し、New Segmentを2回実行→Save ProjectでJAZPと2文書を保存→Propertiesで日本語名を変更してEnter→New Projectの未保存確認をCancel→再保存→内部窓をClose→Treeのdouble-clickで再開→終了、を確認した。WindowのTileは内容領域menuからkeyboardで選択し、2窓の横並びを目視確認した。

保存したProjectを別プロセスのDebugアプリで開き、Treeに2文書と日本語名が復元し、先頭のSegmentを表示して正常終了することを確認した。現在、ウィンドウ位置の保存・自動復元は行っていない。

Producer向け外観は、3段toolbar、灰色の面、立体枠、内部窓の青いtitle barと四角い操作ボタンを独自に描画する。色・寸法・自作記号はI（推定・Mac補完）であり、原版画像の複製やpixel一致ではない。

追加の画面操作では、閉じた文書のTree選択→Propertiesの切替→Escape取消し→名前をEnterで確定→選択した文書だけUndo、Cascade、Close All→Treeからの再開、保存済みProjectからNew Projectへの切替を確認した。TreeのAX操作でも選択が働くようにし、文書名をaccessibility名へ出す。縮小時に内部窓の右端が隠れる問題を修正し、約980×625 logical pointsでもCloseボタンとBandsまで表示されることを確認した。

R1の全受入は未完了。原版に近いNew Filesの文書種別選択、より細かなPropertyページとfocus・shortcutの整理を続ける。新規作成・実編集はSegmentが対象で、その他の既知RIFF文書は保持して開く段階。primaryとactive窓の独立した演奏状態はR3へ接続する。

Project保存は子文書を個別に安全に保存し、最後にProjectを置換する。複数ファイル全体の一括原子的commitではない。途中失敗では保存済みの子文書を残し、旧Projectと正確なdirtyを保持して再試行できる。欠落した参照は削除せず、参照未解決のまま別directoryへ移す操作は拒否する。

## 再実行と証拠

手順は[開発環境](building.md)。生成したJSON・PNG・作業ProjectはGit対象外の`local/evidence/r0/`、`local/evidence/r1/`にある。ソース・CTest・本記録を追跡し、大きな画像や個人の実行パスを正式fixtureへ混ぜない。

- `r0/core-audio-debug.json`、`r0/core-audio-release.json`：上表のcallback計測。
- `r0/sequence-debug.png`、`r0/sequence-release.png`：その時点の発音試作画面。最新外観の正本とはしない。
- `r1/NativeProject.pro`と2つのSegment：UI操作で生成した作業用Project。
- `r1/reopened-debug.png`：別プロセスでの再読込と、3段toolbar・青い内部title bar。
- `r1/reopened-release.png`：最新Release版での再読込・画像出力・正常終了。

次はR1のNew Files等を仕上げ、R2でSequence編集・Properties・履歴・保存・演奏を拡充する。signed logical timeとoffsetを持つ音符の編集、CC、複数選択、長さ・snap・Quantize・copy/paste、Segment設定、拍子を反映するgridが対象。R3〜R7は未完了であり、アプリ全体の完成・原版互換の証明とは扱わない。
