# UIF-04-36 Secondary Auditionの境界候補とAlign Options

| 来歴・画像ID | 目視した状態 |
| --- | --- |
| O・`out-12-boundary-choices.jpg` | Segment’s Default、Immediate、Grid、Beat、Barline、Align to Beat、Align to Barline、Align to Segment、End of Segment、End of Segment Queueの順。選択中の先頭行は青い。画像は196×122 px。 |
| O・`out-13-align-preview.jpg` | Align to Barlineを選ぶと右上の4択が有効になり、at any Timeが選択される。Start at next markerは灰色。画像は448×240 px。 |

原版の資料は一覧と選択直後の状態を記録している。End of Segment Queueを選んで試聴を開始した観測はない。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export-live.md#枠単位の試聴設定) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-36/original.sha256)

L。変更前の一覧は9項目で、Segment EndがAlignの前にあり、Align to Segment Endと表記されていた。10項目の名前と順序を揃え、表示順とBookmarkの保存値を対応付けた。保存済みの境界値0〜8を維持し、末尾のQueueに9を追加した。明示したAlignでは無効なStart at next markerの値を起動時に使わず、Segment’s Defaultでは従来の文書設定の扱いを使う。[変更前の一覧](../../local/evidence/ui-fidelity/UIF-04-36/before-list.jpg) · [一覧の比較](../../local/evidence/ui-fidelity/UIF-04-36/list-comparison.png) · [境界の実装](../../apps/desktop/src/appearance/SecondaryToolbar.cpp)

macOS 15.6.1のReleaseで、前回の合成Projectを使い、1280 ptと900 ptの親窓で照合した。展開した一覧は194×122 ptで、原版の切り出しより2単位狭く、縦寸法は一致。マウスとキーでAlign to Barlineに切り替え、4択が有効、at any Timeが選択済み、マーカー欄は無効になることを確認した。900 ptではTabでラジオ群へ入り、矢印でon any Gridとon any Beatを選べた。両幅でOKを押して開き直すとon any Beatを保持した。ダイアログのタイトルバー、文字、無効なチェック欄の塗りには差が残る。[Alignの比較](../../local/evidence/ui-fidelity/UIF-04-36/align-comparison.png) · [900 ptのAlign](../../local/evidence/ui-fidelity/UIF-04-36/narrow-align.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-36/ax.json)

両幅の別プロセスで、60 BPMのPrimary Hostに対し、枠1のCue AをAlign to Barline／on any Beatで試聴した。Core Audio callbackで1秒手前に無音の待機を確認した。発音開始は両方とも48 kHzの48,000フレーム目。最初の発音確認時にPrimaryとSecondaryの位置は一致した（860／868 ticks）。比較用PRO・参照ファイルはSHA-256が一致し、Release CTestは145件成功。実音の録音・聴取は未実施。[発音位置の検査](../../local/evidence/ui-fidelity/UIF-04-36/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-36/ctest-release.log)

UIF-04-36は一覧とAlignの画面・操作を修正して受入。Queueは別のProjectコピーでBookmarkに保存し、別起動で復元して `sopt` の境界値9を照合した。開始操作は先行Secondaryが必要と案内する。SDKは `pFrom` に先行Secondaryの再生インスタンスを要求する。原版が選ぶインスタンスの根拠とMacの予約再生が残っており、この発音経路は保留とする。[Queue復元](../../local/evidence/ui-fidelity/UIF-04-36/queue-reopened.jpg) · [起動時の案内](../../local/evidence/ui-fidelity/UIF-04-36/queue-message.jpg) · [DirectX SDKのPlaySegmentEx](https://documentation.help/DirectMusic/idirectmusicperformance8playsegmentex.htm)
