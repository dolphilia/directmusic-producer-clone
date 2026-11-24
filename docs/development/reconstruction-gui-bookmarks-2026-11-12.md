# GUI-04D Secondaryの準備時間とBookmarks

2026-11-12（日本時間）。原版の全表示（O）に従い、StandardとTransportの間にBookmarksを置いた。同梱Help（D）のSecondary設定には、Quick ResponseとAfter Prepare Time、およびBookmarkへの保存がある。[原版の全表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) · [原版のHelp図と調査](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export.md#primary-と-secondary)

## 実装

- Quick Responseは選んだ境界で開始する。After Prepare Timeは予約時の音声出力フレームから1秒を経過した後、最初に成立する境界を選ぶ。1秒はDirectX SDKの既定値を採ったMacでの実装判断（I）。待機中の取消しと全体Stopは予約を解放する。単独のImmediate試聴は準備時間の終了フレームから開始する。[DirectX SDKの準備時間](https://documentation.help/DirectMusic/idirectmusicperformance8getpreparetime.htm) · [境界フラグ](https://documentation.help/DirectMusic/documentation.pdf)
- AddでPrimary、Secondaryの表示枠数、各枠のSegment／Motifと試聴設定を記憶し、Save Projectで保存する。Recallは停止中に対象を呼び戻し、開始操作で試聴する。UpdateとDeleteは選択したBookmarkに作用する。段の表示はViewの設定に保存する。
- BookmarkはProjectのMac拡張 `LIST pbmk` に保存する。SegmentはGUID、MotifはStyleのGUIDと名前で解決する。参照が欠けると名前と設定を保ったまま、その枠の再生を無効にする。候補から再選択し、Updateで記憶し直せる。SegmentのGUID変更とUndo／Redoでは参照を更新する。Bookmarkの保存と呼び戻しでSegmentの境界設定は保持する。[Project形式の実装](../../modules/formats/src/project.cpp) · [Projectの保存・GUID更新](../../modules/project/src/session.cpp)

## Releaseでの照合

作業コピーの `Secondary Slots.pro` で、PrimaryのHostを60 BPM・12/4、Secondaryの1枠目をCue A、2枠目をToolkitのChime Motifにした。空の4枠と無効な再生ボタンを確認してから、1枠目の再生ボタンを右クリックし、BeatとAfter Prepare Timeを確定した。2枠目はAfter Prepare Timeへの変更を取り消した。Bookmark `Prepared Cues` を追加してProjectを保存した。

| 操作 | 結果 |
| --- | --- |
| 別プロセスのRecall | Host、Cue A、Toolkit／Chimeが復元された。1枠目はBeatとAfter Prepare Time、2枠目はImmediateとQuick Responseだった |
| 再演奏と収録 | MacBook Proのスピーカーを48 kHz／256 framesで使用。Host開始から2,560 framesでChimeが発音し、Cue Aは最初の拍を通過して96,000 frames（2秒）で発音した。予約中の表示から演奏中の表示に切り替わった |
| 個別停止 | 1枠目を停止要求すると10秒のBeatからWaveの解放が始まった。Core AudioのWaveカウンターは384,719 framesで、8秒の演奏と解放区間を含む。ChimeとHostは演奏を続け、Panic後はWAV末尾とcallbackの両方で無音を確認した |
| 参照が欠けたProject | Cue Aを省いたコピーでRecallすると1枠目は `Unavailable: Cue A`、開始ボタンは無効だった。Cue Bを選ぶと開始できる状態になり、UpdateとSave ProjectでCue BのGUIDを保存した。2枠目はChimeを保持した |

独立したRIFF読み取りで、元のProjectとの差分が `LIST pbmk` の追加であること、再選択では保存先のGUIDだけが対応する値へ更新されたことを確認した。子文書6件のSHA-256は保持した。WAVは957,696 frames。保存パネルが前の試験のフォルダを使ったため、WAVを今回の証拠ディレクトリにも複製した。[入力・収録・独立検査](../../local/evidence/gui04d/) · [照合値](../../local/evidence/gui04d/verified.json)

Release／DebugのCTest各141件、core ASan／UBSan 140件が成功した。 `transport_secondary` は準備時間内のBeatを見送り、次のBeatで開始すること、全体Stopで予約が消えること、単独試聴の開始フレームを検査する。 `project_session` は99枠の設定、重複名の拒否、GUID変更と履歴、欠落参照と無変更再保存を検査する。[Transport試験](../../tests/transport_tests.cpp) · [Project試験](../../tests/core_tests.cpp)

後続の照合ではControlling Segmentと3種のCut Offを共有時計・保持音へ接続した。音響録音・聴取と物理MIDI実機は対応する工程に残る。[Controlling SegmentとCut Offの検証](reconstruction-gui-manual-control-2026-11-12.md) · [GUI-04Dの受入条件](../plans/original-gui-fidelity-plan.md#補助表示と試聴設定の受入)
