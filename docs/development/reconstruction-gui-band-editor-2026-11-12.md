# Band0の子窓・PChannel・保存の照合

2026-11-12（日本時間）。GUI-05AをmacOS arm64のReleaseで確認し、GUI-05Bのうち埋め込みBand0の保存値と別起動後の表示まで照合した。根拠はコミット `e48dba8d07ba373fe14b3741fbc44f5b54025c6b` に含まれるSEG-09の原版5.3.0.900での操作、撮影、保存値。Macの合成Projectは4/4・120 BPMで、2303 tickで切り替わるBand0とPChannel 1・2・10の音符を持つ。実機操作時のメインウィンドウは1280×828 pt、Retina 2倍、通常2段表示、子窓は最大化せず比較した。[原版のBand調査](../../legacy/windows/docs/analysis/original-gui/seg-09-band-editor.md) · [Macの初期画面](../../local/evidence/gui05-band/01.png) · [合成入力の生成手順](../../local/evidence/gui05-band/fixture.cpp)

| 原版の状態 | Mac Releaseで確認したこと |
| --- | --- |
| Band0の前後、楽器欄とLocate Band（撮影56〜64） | 開いたPart 1は先頭で `No Instrument`、第2小節で `Piano 1`。`Open Band Editor` でSegment1所有のBand0を開いた。閉じるとPartと第2小節頭の編集位置に戻った。`Locate Band` を実行しても編集位置は同じだった。対象のBands行は初めから表示範囲内だった |
| 一覧、格子、Properties（撮影65〜70） | `PCh#`・`PCh Name`・`Instrument`・`Oct`・`Trans`・`Priority` を左に表示した。番号1の赤いマーカーを右上へドラッグし、`Pan R29`・`Vol 92` にした。行のダブルクリックで開いたPropertiesでもPanとVolumeは92だった。Organのメニューで `Organ 1` を選んだ後も両値を保持した |
| PChannel追加、Room、空のDLS選択（撮影73〜86） | 初期の1件に2、10を追加すると次候補は11になった。Cancel後は1件、再入力してOK後は3件。2の `Piano 1` と10の `Standard` は灰色で、10のInstrumentチェックを入れると `Room` を選べた。`Other DLS...` では選択肢が空でOKは無効。Cancel後は `Room` のままだった。`No Keys` を適用してUndoし、保存したRoomの全キーのビットマスクが復元された |
| Bands行から開く、保存・復元（撮影88〜98） | Bands行のBand0をダブルクリックすると、Partから編集した3行と格子が見えた。閉じてF11を開くとBand0のイベントPropertiesで論理2304、実2303を確認できた。Projectを保存して別プロセスで開き直すと、一覧と `Pan R29`・`Vol 92` が復元され、展開した親のPChannel 10の楽器欄も `Room` になった |

SGPをアプリのコーデックと独立したPythonスクリプトで解析した。`bd2h` の論理2304・実2303とBands以外のトラックのバイト列を保持し、Instrumentの有効ビットとpatch、Pan、Volumeは下表のとおりだった。入力SGPのSHA-256は `81e0ae146316e596c77ebf83e4109b23f9988e69617016d5fbf372fd1c726e1b`、保存後は `3d385c600a9e14cfe74a3997631bfe1278246162b0e227c953d25c6eb044ddcf`。`bins` のフィールド順とPriorityの意味は形式資料を参照した。[独立照合スクリプト](../../local/evidence/gui05-band/verify.py) · [照合結果](../../local/evidence/gui05-band/verified.json) · [MicrosoftのDMUS_IO_INSTRUMENT仕様](https://learn.microsoft.com/en-us/previous-versions/ms807928%28v%3Dmsdn.10%29)

| 表示PChannel | 保存PChannel | Patch | Pan | Volume | Instrument |
| --- | ---: | --- | ---: | ---: | --- |
| 1 | 0 | `0x00000010` | 92 | 92 | 有効 |
| 2 | 1 | `0x00000000` | 64 | 64 | 無効 |
| 10 | 9 | `0x80000008` | 64 | 64 | 有効 |

再起動後に先頭から演奏し、Band0の前では両Partが `No Instrument`、通過後は `Organ 1` と `Room` になった。48 kHzのCore Audio callbackが非ゼロ25,436 frames、ピーク0.20828を記録し、停止後は `primaryPlaying=false`。DebugとReleaseのCTestは各137件、core ASan／UBSanは136件が成功した。`band_edit` でPChannel一括更新時の未知フィールドの保持と重複拒否、`band_ownership` で物理時刻・トラックグループ・未割当を考慮した検索を追加検査した。[callback計測](../../local/evidence/gui05-band/reopened-after-playback.json) · [Bandの回帰試験](../../tests/band_tests.cpp)

Macでは `PCh Name` に表示番号を使い、Priorityは保存済みの値か `Standard` を表示する。DLS鍵盤範囲はBandの下段に置いた。今回の合成入力には比較対象の3 Partに加えてPChannel 2・10の空Partが2行ある。GUI-05Bでは同じ3 PChannelの表示と、チャンネルを単独で識別できる音符を持つ入力で、打楽器鍵盤の名称、境界での発音切替、WAVの左右レベル、外部参照とStyle所有を照合する。画面外へのLocate Band、複数Bandの同拍操作、狭い窓の比較、実音の録音・聴取は未検証。[次の受入条件](../plans/original-gui-fidelity-plan.md#専用エディターと統合の比較順)
