# AudioPathとToolGraphの割当フォーム

段階2。SegmentのEdit → Assign AudioPathと、独立ToolGraphのAssign to AudioPathから開く親フォームを `TextChoiceContent` へ移した。本文、枠、ラベルとボタンはReskiaの専用ビュー、入力とAXはAppKitが担当する。候補一覧は既受入の `ClassicChoicePopup` で提示する。比較構成は従来のフォームを使う。標準Releaseのモーダルの開始・終了と配置には既存の `TopLevelWindow` を使い、選択したIDを既存の文書編集へ渡す。[割当の接続](../../apps/desktop/src/Main.cpp#L7756) · [共用ビュー](../../apps/desktop/src/appearance/TextChoiceContent_mac.mm) · [候補欄の先行検証](macos-juce-retirement-audiopath-assignment-choices-2026-11-30.md)

| 対象 | SHA-256 |
| --- | --- |
| 比較用arm64実行ファイル | `7f84374ed06d79f64073fc4a2ee1af1f785588adeb0f6d85ef1efeef2f95ac29` |
| 比較用ZIP | `a323bfab363c5969a77dcfe5d70258dcf174c53ce26f79433569cc4887979602` |
| 展開済みarm64実行ファイル | `de987f97007624e91622e67c61cd6627c680d1366aab2ed0217a8afffb7810b4` |
| アドホック署名済みZIP | `61e4b8e09915257f2b69030c1561e6c7c3fa7f56086c19e5139a220f7ffd9a3a` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Path Designer Proof.pro` | `3f890760c436c96941fc7db521fa0fe4f5b2e5b03276d8ed1594b01d6adf296c` |
| `Send Arrangement.sgp` | `355b7dcdbf74a69bf0445330d39c5f5cd44f27e80147591e88bbd9d613be66e2` |
| `Path Study.aup` | `8f48daa52030adbe46fecdf7e220e1659a89758fbe5452407f015d99ef4874a7` |
| `Velocity Order.tgp` | `ed2ae6ff33b669035cbfad286624f18d42186f03b11272a8950fea1aaffb5682` |
| `Studio PCM.dlp` | `33ca33ea9e968dc3d4368d418d387afb968df69f5187c0c0631954c35d94a181` |

空の場所へ展開し、arm64と `codesign --verify --deep --strict` を確認した。専用ビューとAppKitボタンの依存にJUCEヘッダーは含まれなかった。標準ReleaseのCTest全160件と比較構成の全159件が通過した。[候補と描画依存](../../local/juce-retirement-dec01/assignment-parents-final-candidate/) · [標準CTest](../../local/juce-retirement-dec01/assignment-parents-final-release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/assignment-parents-compat-ctest.log)

## 画面と入力

`Path Designer Proof.pro` の作業コピーで `Send Arrangement.sgp` と `Velocity Order.tgp` をTreeから開いた。Assign AudioPathは494×184 pt、Assign ToolGraph to AudioPathは379×184 pt。先行の英語1280 ptと日本語900 ptでフォーム、候補とTab順を採取した。日本語表示でもフォーム内の文言は先行と同じ英語だった。新フォームはAppKitのAX矩形が各辺1 pt広く、初期フォーカスを点線で表示する。TabはApply／Assign → Cancel → AudioPathと巡り、一覧のEsc後は選択欄から次のボタンへ移る。タイトルや本文の文字輪郭にも差がある。[英語2×の先行](../../local/juce-retirement-dec01/assignment-parents-baseline-en2/) · [日本語2×の先行](../../local/juce-retirement-dec01/assignment-parents-baseline-ja2/)

共用ビューで、選択欄を左右キーでも操作できるようにし、CancelにフォーカスしたときのReturnを取消しにした。SegmentでPath StudyからUse Transport Defaultへ左右キーで移動し、CancelをReturnで押すと再表示時にPath Studyが残ることを先行と新候補で照合した。[先行のキーボード操作](../../local/juce-retirement-dec01/assignment-parents-baseline-keys-en2/) · [新候補のキーボード操作](../../local/juce-retirement-dec01/assignment-parents-verified-keys-en2/)

英語2×の一覧はAssign AudioPathが `487,438,395,44` pt、ToolGraphの割当が `534,458,303,44` pt。どちらも候補行は20 ptで、先行と同じ矩形で操作できた。`--snapshot-project-choice` の親フォームと実画面は363,584画素中536画素と278,944画素中555画素に差があり、どちらも最大RGB差は1だった。`--snapshot-alert-choices` で日本語2×の両一覧も採取した。画面との差は69,520画素中158画素と53,328画素中195画素で、最大RGB差はどちらも1だった。[AudioPathの診断](../../local/juce-retirement-dec01/assignment-parents-verified-segment-diagnostic/) · [ToolGraphの診断](../../local/juce-retirement-dec01/assignment-parents-verified-graph-diagnostic/) · [AudioPath一覧](../../local/juce-retirement-dec01/assignment-parents-verified-segment-popup/) · [ToolGraph一覧](../../local/juce-retirement-dec01/assignment-parents-verified-graph-popup/) · [画素比較](../../local/juce-retirement-dec01/assignment-parents-pixels.txt)

フォームごとの `PRODUCER_SEGMENT_AUDIOPATH_ASSIGNMENT_SURFACE_FAILURE` と `PRODUCER_TOOLGRAPH_AUDIOPATH_ASSIGNMENT_SURFACE_FAILURE` を `initial` にすると、AppKitに状態を表示した。再描画後は前者でTransport既定へ切り替え、後者でPrimaryの組み込みAudioPathへToolGraphを割り当てた。保存と別起動後に、既定値とTreeの組み込みToolGraphをそれぞれ確認した。[Segmentの初回失敗と復旧](../../local/juce-retirement-dec01/assignment-parents-verified-segment-initial/) · [ToolGraphの初回失敗と復旧](../../local/juce-retirement-dec01/assignment-parents-verified-graph-initial/)

既定ホストで各フォームと候補一覧を個別に開き、`resize` の強制失敗と同じディスプレイの2×→1×→2×を確認した。前のReskiaフレームを保持し、倍率を戻したフォームは363,584画素と278,944画素、一覧は69,520画素と53,328画素のすべてが往復前と一致した。フォーム復旧後の割当・保存・再表示と、一覧復旧後のEscを照合した。倍率の異なる物理ディスプレイ間の移動と音響録音・聴取は統合試験に引き継ぐ。[Segmentフォームの倍率変更](../../local/juce-retirement-dec01/assignment-parents-verified-segment-resize/) · [ToolGraphフォームの倍率変更](../../local/juce-retirement-dec01/assignment-parents-verified-graph-resize/) · [Segment一覧の倍率変更](../../local/juce-retirement-dec01/assignment-parents-verified-segment-popup-resize/) · [ToolGraph一覧の倍率変更](../../local/juce-retirement-dec01/assignment-parents-verified-graph-popup-resize/)

共用ビューを使うMotif Bandと再生中のTransitionも通常の入口から再試験した。Tab順、一覧の取消し、親フォームの取消し後に素材のハッシュが一致した。[Motif Bandの回帰](../../local/juce-retirement-dec01/assignment-parents-regression-motif/) · [Transitionの回帰](../../local/juce-retirement-dec01/assignment-parents-regression-transition/)

## 保存、履歴と音声

Path Studyの初期選択からUse Transport Defaultへ切り替えると、保存SGPから `DMAP` が外れた。Undo後は入力SGP、Redo後は既定に戻したSGPと全バイト一致し、別起動したAssign AudioPathにも既定が出た。Path Studyを再度割り当てると同じ `DMAP` が組み込まれ、`segh` のAudioPath使用フラグが立った。

`Velocity Order.tgp` は、まずSend Arrangementの組み込みAudioPathへ、続けて独立したPath Studyへ割り当てた。編集した側の文書を保存し、両方でUndo前とUndo後、Redo後のバイト列を照合した。別起動したTreeから各ToolGraphを開き直した。独立RIFF照合で、どちらの `DMAP` にも入力と同じ `DMTG` が入り、他のAudioPathデータとSegmentのTrackを保持した。既定へ戻したSGP、ToolGraphを組み込んだSGP、独立AUPはそれぞれ先行の保存ファイルと全バイト一致した。[英語2×の保存と別起動](../../local/juce-retirement-dec01/assignment-parents-complete-en2/) · [日本語1×の保存と別起動](../../local/juce-retirement-dec01/assignment-parents-complete-verified-ja1/) · [独立RIFF照合](../../local/juce-retirement-dec01/assignment-parents-verified-riff.json)

組み込み先への割当を保存したProjectの作業コピーを使い、診断用dylibを外して先行・新候補をそれぞれ通常起動した。MacBook Pro内蔵出力の48 kHz Core AudioでPlay From Startと別プロセスでの再演奏を確認した。4実行ともDLS 72,000フレーム、ピーク0.017006235197186、2秒で自然終了し、終了後のピークとルーティング欠落、描画期限超過、外部コールバック欠落は0だった。0〜3,072 tickの48 kHz・16-bitステレオ96,000フレームは先行と全バイト一致した。WAVのSHA-256は `df2bfb8f1835b64d0f5be48af7776fbb2f7361b50e4aa833c8e0001fcdec82f8`。[先行のCore AudioとWAV](../../local/juce-retirement-dec01/assignment-parents-audio-reference/) · [新候補のCore AudioとWAV](../../local/juce-retirement-dec01/assignment-parents-audio-new/) · [独立照合](../../local/juce-retirement-dec01/assignment-parents-verified-riff.json)
