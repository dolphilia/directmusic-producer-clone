# UIF-05-34 既存のClock Time項目へのWaveループ反映

## 原版の観測

O。Wave文書でForwardの範囲を保存して既存のSfxCow項目へ戻ると、Loopはオフのままで、Start 22,008、End 33,010、Length 11,003が灰色で表示される。Segmentを保存すると編集用 `wvcu` にこの範囲が入り、再生用 `waih` の両端は0。Loopをオンにすると同じ点が編集可能になり、直下に灰色の参照元値が残る。Timeline後半の波形が反復する形になり、次の保存で `waih` にも同じ範囲が入る。[オフで戻った画面](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-22-existing-after-return.jpg) · [オンで編集可能になった画面](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-25-existing-enable-loop.jpg) · [保存結果](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-document-loop.md#保存値)

D。配布アーカイブ `DMP9.zip` の `Tutorial-FinishedProject` から原版の6組のSGPとWVPを取得し、実行せずに読み取った。6組とも `LIST wave` 内に28バイトの `wvcu` を持つ。オフセット4と8のDWORDは0と参照元の最終サンプルを示し、`waih` のオフセット52と56は0。SfxCowでは `wvcu` の7 DWORDが `0, 0, 63867, 0, 0, 1, 1`。同梱 `WaveStripMgr.dll` の静的確認でも28バイトの読み書きを確認し、原版観測の保存表と照合した。取得物は検証用の `local/` に保持した。[配布アーカイブの掲載元](https://www.vgmpf.com/Wiki/index.php?title=DirectMusic_Producer) · [RIFFとSHA-256の検証結果](../../local/evidence/ui-fidelity/UIF-05-34/verification.json)

## macOS Release版の照合

L。UIF-05-33で保存した44.1 kHz、16-bit、monoのSfxCow合成素材で続けた。900 ptではTreeからWave文書を開いて親Segmentへ戻った。両幅の浮動Wave PropertiesでLoopオフの灰色欄とその直下の参照元欄に、Start 21,838、End 33,055、Length 11,218を確認した。1280 ptではクリック、900 ptではSpaceでLoopをオンにした。各入力欄とLock Loop Lengthが有効になり、参照元値は灰色で残った。別の確定操作を介さずTimelineが更新され、波形後半に反復が現れた。画面全体は2,560×1,656 px／1,800×1,656 px。[1280 ptのオフ](../../local/evidence/ui-fidelity/UIF-05-34/main-off.jpg) · [900 ptのオン](../../local/evidence/ui-fidelity/UIF-05-34/narrow-on.jpg) · [両状態のTimeline差・1280 pt](../../local/evidence/ui-fidelity/UIF-05-34/main-timeline-comparison.png) · [両状態のTimeline差・900 pt](../../local/evidence/ui-fidelity/UIF-05-34/narrow-timeline-comparison.png)

L。File Saveで、Loopオフは `wvcu` に21,838〜33,055、`waih` に0／0。Loopオンでは両方に21,838〜33,055を確認した。オフとオンのファイル差は `waih` の端点の4バイト。各状態のSGPは両幅で全バイト一致した。WVP・PROはUIF-05-33の入力と一致。別プロセスで各SGPを読み、表示値、チェック状態、入力欄の有効・無効を確認した。既存 `wvcu` の他のバイトを保持する回帰をWave Trackテストに追加し、Release CTest 145件が成功した。[Loopオフの別起動](../../local/evidence/ui-fidelity/UIF-05-34/reopen-off.jpg) · [Loopオンの別起動](../../local/evidence/ui-fidelity/UIF-05-34/reopen-on.jpg) · [独立検証](../../local/evidence/ui-fidelity/UIF-05-34/verification.json) · [CTest](../../local/evidence/ui-fidelity/UIF-05-34/ctest-release.log)

両幅の表示、既存項目での切り替え、描画、保存と別起動を修正して受入。浮動シートではLoop切り替え時に同じ項目の編集中の値も適用する。Clock TimeはMacの単一入力欄を継続し、原版の分割欄との差が残る。波形の照合は合成PCMを使った。取得した配布素材と調査時の凍結入力の同一性、保存したSGPのWindows版での開き直し、Segment再生の音声比較は未検証。参照元ループの再編集後にいつ参照側へ反映されるかは後続のケースで照合する。
