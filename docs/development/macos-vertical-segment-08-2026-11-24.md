# VSEG-08 通常Releaseの統合候補の途中記録

2026-11-24（日本時間）。和声系トラック、Parameter Control、Segment Trigger／Scriptを接続した通常Release `VSEG-06/References.app` で、既存の縦型再生と横型への切り替えを回帰確認した。構成はVSEG-00と同じ外部ビルド先。実行ファイルのSHA-256は `ff35df0c5315e89135423e6ff2c55843158869012bf9f8ed6dc7c93a84b135f6`。コンパイルとCTest 157件を確認した。[ビルドと編集の記録](macos-vertical-segment-06-2026-11-24.md)

1280／900 ptの通常ウィンドウで `Vertical Playback.pro` を先頭から再生し、鍵盤追従、ページ送り、鍵盤追従、横型、縦型の順にツールバーで切り替えた。鍵盤追従ではロール下端の描画tickと演奏tickが一致し、ページ送りでは同じ演奏runで表示開始tickが移った。両幅とも内蔵出力の48 kHz Core Audio callbackに非ゼロ出力があり、停止後は出力peakが0になった。1280 ptで再生方式を切り替えながら自然終了まで収録した演奏SMFは、同じProjectを着手時の横型で再生したSMFと全バイト一致した。第1音・和音・長音・ページ境界付近の発音順と時刻の比較には、VSEG-01の独立SMF照合も使った。[再生の基準](macos-vertical-segment-01-2026-11-24.md)

`local/evidence/vertical-segment/VSEG-08/` の `playback-1280.log` と `playback-900.log`、`midi-retry.log`、`midi.sha256` を参照する。画面と診断の時系列はVSEG-01の `after-references-vertical-1280/`、`after-references-vertical-900/`、演奏SMFと収録時の診断は `midi-after-references-vertical/` にある。SMF収録の初回は保存先ダイアログの操作が完了しなかった。再試行で保存先を確定し、自然終了まで採取した。

## 同じProjectでの編集、履歴、別起動

新しい通常Release `VSEG-04/Shared.app` で、`Vertical Playback` を基にWaveと参照用の子Segmentを加えた `Vertical Integration.pro` を使った。1280 ptで横型から縦型へ切り替え、Tempoの幅を18 pt広げ、Sequenceトラックと時間範囲を選択した。この時点のSGPは表示変更前と一致した。縦型で、同じ親Segmentに以下の5件を順に確定した。

| 操作 | 保存値 |
| --- | --- |
| ノートの移動 | PChannel 1のC4を、0 tickから768 tickのD4へ移動。長さ1,536 ticks |
| Expressionの開始端 | 2,304→3,072 tick、長さ1,536 ticks、値104→80 |
| Partヘッダーから音色を変更 | BandのPChannel 2、Piano 2（プログラム1） |
| Music TimeのWaveを移動 | 2,304→3,072 tick、長さ768 ticks、source offset 0、Layer `a` |
| Segment Triggerを移動 | 論理位置3,840 tick、物理位置3,863 tick、参照先 `01 Integrated Child` |

横型へ切り替えて5回Undoした保存物は編集前、5回Redoした保存物は編集後と、それぞれ全バイト一致した。縦型へ戻して別プロセスで復元し、鍵盤追従の再生を開始して同じ演奏runのままページ送りへ切り替えた。Core Audio callbackの診断でWave 24,000 frames、子Segmentの起動と、Panic後の無音を確認した。

`integration.cpp` と `integration-input/` に入力の生成条件、`verify-integration.py` と `integration.log` に操作と結果、`integration-1280/` に設定、画面、編集済みSGP、`replayed.json` がある。1280／900 ptで再生表示と横型への切り替えを再試験し、基準Projectの横型との演奏SMF全バイト一致も確認した。`shared-1280.log`、`shared-900.log`、`shared-midi.log` と `shared-midi.sha256` に記録した。[通常ReleaseのハッシュとCTest](macos-vertical-segment-04-2026-11-24.md)

編集済みの同じProjectを同じ通常Releaseの横型と縦型で別起動し、自然終了まで演奏した。縦型では鍵盤追従からページ送りに切り替え、ページを送った後に鍵盤追従へ戻した。演奏SMFは882 bytesで全バイト一致した。SHA-256は `1d7b3d6aa7864ebf60fbb05bd9c369cf9495dfdca15c5901c4111e2c7907cc9c`。さらに、編集済みProjectの0〜6,144 tickを各表示で開き、48 kHzステレオの範囲WAVを192,000 frames書き出した。WAVも全バイト一致し、SHA-256は `b98234c1da2fa1efbb7007af91f38d4e84dbbca061296a575b06b81e47cb871a`。`edited-horizontal/`、`edited-vertical/`、`edited-midi.sha256`、`verify-integration-midi.py` と `integration-wav/`、`integration-wav.log`、`verify-integration-wav.py` に収録と再現手順がある。縦型SMFの初回は保存先ダイアログで停止したため、ファイル名欄とSaveボタンを個別に操作して収録した。

## 独立Secondaryと手動Transition

通常Release `VSEG-07/Variation.app` で、縦型のSecondary子ウィンドウを前面にしたとき、その演奏位置を使って追従するようにした。候補のハッシュとCTestは [VSEG-07](macos-vertical-segment-07-2026-11-24.md) に記録した。比較素材は実施済みの `Transport Boundaries.pro` の複製。[入力の出自](reconstruction-r3-secondary-transition-2026-11-11.md)

1280 ptでPrimary Leadの再生中にツールバーの枠1からSecondary Waveを発音させた。Core Audio callbackの診断にSecondaryの1,536 framesがあり、Secondaryの子ウィンドウを前面にすると鍵盤追従でロール下端とSecondaryの再生位置が2,490 tickで一致した。ページ送りへ切り替えてもSecondaryは続き、枠1を停止するとPrimary Leadは同じ演奏runのまま続いた。縦型でDestination Leadを前面にし、ツールバーのTransitionで直接切り替えた。保存済みStart 768 tickから始まり、切り替わった先の診断を801 tickで採取した。

900 ptでも同じ素材を開き、Transition OptionsでBridge Toneを選んだ。Bridgeの演奏を295 tickで採取し、その時点では前面にあるDestination Leadのピアノロールに再生位置が表示されなかった。Destination Leadへ移った後の825 tickで鍵盤追従の下端と再生位置が一致した。両ケースともPanic後に音声callbackの出力peakが0になり、元のProjectと参照ファイルは全バイト一致した。

`transport-input/`、`verify-transport.py`、`verify-bridge.py`、`transport.log`、`bridge.log` と `transport-1280/`、`bridge-900/` に設定、画像、診断を置いた。発音時刻の独立SMF照合は上記の統合Projectで実施した。残るS1〜S6の影響範囲と各編集段階の確認は計画書から再開する。音響録音・聴取と物理MIDIは未実施。

## Wave対応後の再試験と既存の範囲WAV

`VSEG-07/WaveRows.app` で、1280 ptの統合編集5件を入力からやり直した。横型でのUndo／Redo、縦型の別起動、Wave 24,000 framesを確認した。同じ候補で横型1280 pt、縦型900 ptのSMFを収録し、縦型の演奏中にページ送りと鍵盤追従を切り替えた。SMFと範囲WAVのSHA-256はそれぞれ上記 `Shared.app` の照合結果と同じだった。`verify-wave-rows-integration*.py`、`wave-rows-integration-1280/`、`wave-rows-edited-horizontal/`、`wave-rows-edited-vertical/`、`wave-rows-integration-wav/` に再試験を置いた。[候補とCTest](macos-vertical-segment-07-2026-11-24.md)

`VSEG-04/TempoCycle.app` の範囲書き出しで、WGUI-17-01に記録された入力ハッシュと出力条件を使った。S2、S3、S4の内蔵Pattern・外部Style、Echo LowOnは既存の範囲WAVと全バイト一致した。S1はWGUI-17-01のWAVとハッシュが異なるため、この縦型作業の着手前候補 `VSEG-00/Baseline.app` で同じ入力と条件を再実行した。着手前候補と `TempoCycle.app` は192,000 framesが全バイト一致した。WGUI-17-01の候補との差の原因は未特定。`verify-wgui-ranges.py`、`wgui-ranges/results.json` と `wgui-ranges/s1-comparison.sha256` に比較を置いた。今回のS1〜S4では範囲出力を照合した。[WGUIの統合受入](wgui-17-01-2026-11-21.md) · [今回の候補とCTest](macos-vertical-segment-04-2026-11-24.md)

## S5のScript配送とS6の復旧

同じ `TempoCycle.app` を通常起動した。S5の1280 ptでは縦型のScene Arrangementで先頭再生し、S6の900 ptではScene Arrangementの素材を作業コピーから一時的に移し、Treeの `Unavailable` を確認した。素材を戻してScript Designerの `Refresh` を実行すると、利用可能なTreeの行は1件になった。その行からScene Arrangementを開き、縦型で先頭再生した。

両ケースとも768 tickで2件目のScript通知（S5 `S5 verified 8`、S6 `S6 recovered 8`）、Core AudioのDLS 36,000 framesと、自然終了後に停止したFileOutput収録2本を確認した。前後の無音を除いた各バッファのPCMは、WGUI-17-01の対応するWAVと全バイト一致した。Projectと参照ファイルも実施前後で全バイト一致した。`verify-s5-s6.py`、`s5-s6.log`、`s5-vertical-1280/`、`s6-vertical-900/` に画像、実行診断とWAVを置いた。[既存受入](wgui-17-01-2026-11-21.md#s1s6と演奏出力)

## TempoのCycle修正後の統合再試験

同じ `TempoCycle.app` で1280 ptの統合編集を入力から実行し、5件の編集、横型のUndo／Redo、縦型の別起動とWave 24,000 framesを確認した。編集済みProjectから横型1280 pt、縦型900 ptで再度収録したSMFは、前回の両出力と全バイト一致した。縦型の再生中にページ送りと鍵盤追従を切り替えた。0〜6,144 tickの範囲WAVも両表示で前回と全バイト一致した。`verify-tempo-cycle-integration*.py`、`tempo-cycle-integration-1280/`、`tempo-cycle-midi.sha256`、`tempo-cycle-wav.log` に再現手順と結果がある。

## MarkerメニューとEcho Properties対応後の通常Release

統合候補 `TimelineMenus.app` の実行ファイルSHA-256は `9c9baf66d529600e37bfbfd7fce9666462de5e349a1f78dc6fc7c3b18ff45ec0`。VSEG-00と同じ構成済みReleaseでコンパイルし、CTest 157件が成功した。`timeline-menus-build.log` と `timeline-menus-ctest.log` に記録した。

1280／900 ptの通常GUIで、鍵盤追従とページ送りの再生中の切り替え、横型・縦型の切り替え、前面Segmentと演奏元の対応、停止後の無音を再試験した。1280 ptの統合Projectでは、ノート・CC・Band・Wave・Triggerの5件を編集し、横型のUndo／Redoと縦型の別起動後のWave 24,000 framesを確認した。先頭から自然終了までの横型1280 pt・縦型900 ptのSMFと、0〜6,144 tickの範囲WAVはそれぞれ前回同様に全バイト一致した。SHA-256はSMF `1d7b3d6aa7864ebf60fbb05bd9c369cf9495dfdca15c5901c4111e2c7907cc9c`、WAV `b98234c1da2fa1efbb7007af91f38d4e84dbbca061296a575b06b81e47cb871a`。

1280 ptで独立Secondaryを再試験し、縦型のロール下端とSecondaryの演奏位置が2,507 tickで一致した。枠1だけの停止とDirect Transitionを確認した。900 ptではBridge Toneの演奏を279 tickで、縦型Destination Leadへ切り替わった後の鍵盤追従を793 tickで採取した。`verify-timeline-menus-*.py`、`timeline-menus-integration-1280/`、`timeline-menus-edited-*/`、`timeline-menus-integration-wav/`、`timeline-menus-transport-1280/`、`timeline-menus-bridge-900/` に設定、GUI、演奏、保管用の出力がある。再生方式ごとの画面と経時診断はVSEG-01の `timeline-menus-vertical-1280/`、`timeline-menus-vertical-900/` にある。

同じ候補でS1〜S4とEchoの範囲出力、S5とS6のScript配送・欠落復旧・2バッファのFileOutputを再試験した。S1は縦型着手前候補、S2〜S4とEchoはWGUIの対応WAVと全バイト一致した。S5・S6のバッファ別WAVは前後の無音を除くPCMがWGUIの対応WAVと一致した。`timeline-menus-wgui-ranges/`、`timeline-menus-s5-vertical-1280/`、`timeline-menus-s6-vertical-900/` に結果を置いた。

実験機能の通常Releaseでの統合受入を完了した。Echoの複数曲線のドラッグは横型から使える。着手以前のWGUI候補とS1のPCMに残る差、音響録音・聴取と物理MIDIは今回の受入範囲外。試す場合は通常ReleaseでSegmentを開き、Standard Toolbarの `Vertical` と `Keyboard Follow`／`Page Turn` を使う。代表素材は `integration-input/` の `Vertical Integration.pro`、再生位置の検証素材はVSEG-00の `input/playback/Vertical Playback.pro`。[残る操作と追試条件](../plans/macos-vertical-segment-plan.md#進捗表)

通常Release候補、代表入力、画像、診断、SMF／WAV、再現スクリプトをCT2000X8の `archive/2026-11-24/scratch/vertical-segment/` にコピーし、461項目のSHA-256またはシンボリックリンクの参照先を照合した。RTL9210B-CGの作業コピーも参照できる。[保管記録](../../local/external-storage/vertical-segment-2026-11-24.json)
