# SegmentとToolGraphのAudioPath割当欄

段階2の1bで、EditのAssign AudioPathと、ToolGraph文書のAssign to AudioPathから開く候補欄を候補 `722aaaab…` で受け入れた。両ダイアログを `AppOwnedAlertWindow::addClassicChoice` に接続し、個別のJUCEコンボ生成と値取得を除去した。閉じた欄を `ClassicComboPaint`、一覧を `ClassicChoicePopup` で描く。既存の割当コマンドは、選んだ候補に応じて既定に戻すか、Project内のAudioPathまたはPrimary Segmentに組み込んだAudioPathへコピーする。親ダイアログは既存の入力・配置ホストを使う。[割当処理](../../apps/desktop/src/Main.cpp) · [共用部品](../../apps/desktop/src/appearance/ProducerLook.cpp)

## 比較候補と入力

| 対象 | SHA-256 |
|---|---|
| 旧arm64実行ファイル | `67a125f7f0b47efb55ed1b60217bf48cdffbe7ab9f8a1fac50b4e6dfa57beebd` |
| 旧ZIP | `30b5d00aace9d2b11ebdb24491284e92086b05259802646f3e747eed842a323b` |
| 受入時のarm64実行ファイル | `722aaaab488d36bcf8f4080252e3d600b7642f0c15c6947d3a835ad4fff169ce` |
| 受入時のZIP | `4e8bdc5533fe1244ec581456dab39177dc08a59d141f6cc0a2c805a927f9473a` |
| 固定Reskia動的ライブラリ | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Path Designer Proof.pro` | `6de47a50683c6e4df35ce08c1a86774601f16caed58f93986b0c677a6adc3f69` |
| `Path Study.aup` | `8f48daa52030adbe46fecdf7e220e1659a89758fbe5452407f015d99ef4874a7` |
| `Send Arrangement.sgp` | `355b7dcdbf74a69bf0445330d39c5f5cd44f27e80147591e88bbd9d613be66e2` |
| `Studio PCM.dlp` | `33ca33ea9e968dc3d4368d418d387afb968df69f5187c0c0631954c35d94a181` |
| `Velocity Order.tgp` | `ed2ae6ff33b669035cbfad286624f18d42186f03b11272a8950fea1aaffb5682` |

署名済みZIPを空の場所に展開し、arm64、署名、標準Releaseの160 CTestとReskia無効の比較構成159件を確認した。英語1280 pt・2×で候補ごとにProjectを複製して、`--open`、`--ui-settings`、`--monitor-probe` で起動した。AppKit窓・フレームとReskia部品・エディター・Traceを有効にし、機器列挙を省く診断用dylibを指定した。共用欄に接続し直したAudioPath Designerは3欄の開閉、候補確定、保存・別起動、診断PNGを同じ候補で回帰試験した。[候補・ビルド・署名](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/audiopath-assignments-start/>) · [比較構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-audiopath-assignments-start-ctest.log>) · [AudioPathの回帰](macos-juce-retirement-audiopath-choices-2026-11-30.md#割当ダイアログへ展開した後の回帰)

## 英語1280 pt・2×の比較

Treeから `Send Arrangement.sgp` を開き、EditのAssign AudioPathを画面で選んだ。`Path Study` の初期選択を保ったまま一覧をEscで閉じて欄に戻り、親をキャンセルして保存すると元のSGPと一致した。再度開いて `Use Transport Default` を選び、Apply、保存、Undo／Redoと別起動で確認した。旧・新で保存SGPのSHA-256は `106a9083d6656755335e8ea32f41db9378f66649f46f2da4fa0bbbdd5c59c999`。独立RIFF読み取りでDMAPの削除と組み込みフラグを確認した。

`Path Study` をもう一度組み込み、Insert Filesから `Velocity Order.tgp` を追加した。ToolGraph文書のAssign to AudioPathから、`Path Study` と `Send Arrangement / AudioPath` の2件を表示した。Esc後に親の取消しを実行し、再度開いてPrimaryの組み込み先を選んでAssignした。Save Projectで対象Segmentを保存し、別プロセスでもProjectを開いた。旧・新で保存SGPのSHA-256は `b51f4f26a4b45b71466c486a2bed45a758dd522f9615d36c77f6feeaefbeea86`。独立RIFF読み取りで、SGPのDMAPに入力TGPと全バイトで一致するDMTGが含まれ、独立AUPのハッシュとSegmentのTrackが維持されたことを照合した。[旧候補の画像とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-assignments-final-old/>) · [作業中候補の画像とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-assignments-final-new/>) · [RIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-assignments-riff-en2.json>)

Segmentの一覧は `487,438,395,44` pt、ToolGraphは `534,458,303,44` ptで、欄・一覧の配置と表示行のAX矩形は旧・新で一致した。英語2×のRGB差はSegmentの一覧で69,520画素中1,781画素、ToolGraphで53,328画素中2,321画素。Segmentの診断PNGは `--snapshot-alert-choices` と `--snapshot-delay-ms 13000` で採取した。790×88画素で実画面と異なる158画素のRGB差は最大1。SHA-256は `ea152a8b127f2c0965a930a085c4b3f9f64b547128f5fd7f68e19fd34735d9cc`。[診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-assignments-final-new/diagnostic.png>)

## 日本語900 pt・2×の比較

英語試験のInsert FilesでToolGraphを登録したProjectを複製し、AUPとSGPを入力のバイト列へ戻した。この比較素材のProjectのSHA-256は `3f890760c436c96941fc7db521fa0fe4f5b2e5b03276d8ed1594b01d6adf296c`。日本語の編集メニューから割当を開き、取消しと既定への変更、Undo／Redo、別起動を確認した。ToolGraphをPrimaryの組み込みAudioPathに割り当ててSave Projectし、別起動で保存データを確認した。二つの一覧の位置は `297,340,395,44` ptと `344,360,303,44` ptで旧・新の候補行矩形が一致した。英語試験と同じ2種類のSGPが全バイトで一致した。[日本語の旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-assignments-prepared-ja2-old/>) · [日本語の作業候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-assignments-prepared-ja2-new/>) · [日本語のRIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-assignments-riff-ja2.json>)

## 組み込み保存したSegmentの音声

英語2×の比較で保存したProjectを候補ごとに別の場所へ複製し、`Send Arrangement.sgp` の組み込み先と `Velocity Order.tgp` のバイト列を照合した。診断用dylibを外し、`Play From Start` と別プロセスでの再演奏をMacBook Pro内蔵スピーカーの48 kHz Core Audioで確認した。旧・新の全4実行でDLS 72,000フレーム、ピーク0.017006235197186、2秒で自然終了、終了後のピーク0だった。ルーティング欠落、描画期限超過、外部コールバック欠落は0件。音響録音・聴取は統合試験に引き継ぐ。[旧候補の実機記録とWAV](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/assignment-audio-old/>) · [新候補の実機記録とWAV](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/assignment-audio-new/>)

別プロセスで0〜3,072 tickの48 kHz・16-bitステレオ96,000フレームを書き出した。旧・新WAVは全バイト一致し、SHA-256は `df2bfb8f1835b64d0f5be48af7776fbb2f7361b50e4aa833c8e0001fcdec82f8`。Core Audioとオフライン書き出しの前後でProject一式のハッシュを保持した。[新候補の範囲WAV](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/assignment-audio-new/mix.wav>)

## 独立AudioPathへの割当とTreeからの再表示

英語1280 pt・1×で、組み込み先への割当を保存したProjectを開き直し、TreeのSegment、AudioPath、ToolGraphを展開した。組み込みのVelocity Orderを開くと `ToolGraph Name` がVelocity Orderで、独立文書用のAssign to AudioPathボタンを表示しなかった。続いて独立した `Velocity Order.tgp` のAssign to AudioPathで `Path Study` を選び、Save Projectした。別プロセスでPath StudyのTreeから組み込まれたVelocity Orderを開いた。独立AUPのSHA-256は `2cb877296b26ea2eab201ba1efc5ca4dfdab43632c05afc4cb724b4c673830c0`。新旧のAUPは全バイト一致し、先に保存したSGPのDMAPとも一致した。割当前のAUPとの差を入力TGPのDMTGに限定できた。旧・新で欄・一覧・候補行矩形が一致し、英語1×の一覧の画素差はSegmentが827／17,380画素、ToolGraphが1,018／13,332画素だった。[英語1×の旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/assignment-complete-en1-old/>) · [英語1×の新候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/assignment-complete-en1-new/>) · [音声パスとTGPの独立RIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/assignment-closure-en1-riff.json>)

日本語900 pt・1×でも、同じ保存・再表示の操作列を比較した。Segmentへの割当解除、組み込みAudioPathへのToolGraph割当、独立AudioPathへのToolGraph割当の3ファイルが日英・旧新で全バイト一致した。両方のToolGraphを別起動後にTreeから開き、Velocity Orderを確認した。日本語1×で旧・新の欄・一覧・行矩形が一致し、一覧の画素差は英語1×と同数だった。[日本語1×の旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/assignment-final-ja1-old/>) · [日本語1×の新候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/assignment-final-ja1-new/>) · [日英1×と倍率往復後の独立RIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/assignment-closure-matrix-riff.json>)

## サーフェス作成失敗と復旧

英語1280 pt・2×で `PRODUCER_APPKIT_WINDOWS=1` を指定し、`PRODUCER_COMBO_SURFACE_FAILURE=initial` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE=initial` で欄と一覧の初回作成を失敗させた。SegmentとToolGraphの各入口で、一覧を開いた直後の「Choices unavailable」をAppKitの画面から採取した。Reskiaの再描画後に候補を選び、Undo／Redoと保存を行い、組み込みと独立AudioPathのToolGraphを別起動後にTreeから開いた。3種の保存ファイルは通常試験と全バイトで一致した。[Segmentの状態表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/assignment-initial-verify/segment-first-initial-status.png>) · [ToolGraphの状態表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/assignment-initial-verify/graph-first-initial-status.png>) · [復旧・再表示のログと画像](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/assignment-initial-verify/>) · [保存値の独立RIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/assignment-closure-matrix-riff.json>)

英語2×で `PRODUCER_APPKIT_WINDOWS` を外して既定ホストを使い、`PRODUCER_COMBO_SURFACE_FAILURE=resize` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE=resize` を指定した。Segmentの割当一覧を開いたまま同じ画面で2×→1×→2×に変更した。欄と一覧で前のReskiaフレームを保持し、最終2×画像の69,520画素は往復前と一致した。再描画後に既定への切替、組み込みと独立両方の割当、保存と別起動を確認した。倍率の異なる物理ディスプレイ間の移動は統合試験に引き継ぐ。[倍率変更・復旧・保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/assignment-complete-resize/>)
