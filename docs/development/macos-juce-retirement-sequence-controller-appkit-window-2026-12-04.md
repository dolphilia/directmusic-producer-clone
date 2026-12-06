# Sequence Controllerの独立窓をAppKitへ移行

標準構成のAdd New CC Trackは、AppKitのモーダル、共用のController候補一覧とテキスト入力、Reskiaの説明・罫線・ボタンを使う。133件のController候補、RPN／NRPNの有効範囲と保存値の計算を比較構成と共用する。Timelineへの反映とUndo／Redoは既存の編集コマンドを通る。[AppKitの独立窓](../../apps/desktop/src/editors/SequenceControllerWindow_mac.mm) · [候補と保存値](../../apps/desktop/src/editors/SequenceControllerChoices.h) · [親フォームの比較基準](macos-juce-retirement-sequence-controller-parent-2026-12-02.md)

署名済みarm64展開実行ファイルは `83f39b3702a0da72dd1729ec5d0c0c98dd4abaa272ba2ffad09efc3ac5c787dd`、ZIPは `33f45a1b246d8732a8e869e2f4b75a54300bee9424405e79e7fa870958322f14`。標準ReleaseのCTest 160件、比較構成159件が通過した。[候補・署名とCTest](../../local/juce-retirement-dec01/appkit-controller-timed-captions-signed.Lz5Qnn/)

- `Windows Focus Baseline.pro` の `EditPosition.sgp` で英語2×と日本語2×を照合した。128個の番号付き候補を含む一覧の末尾、Esc、初期値0、入力制限、上限16,383と無効値16,384、スピン、Tab、Cancel、Undo／Redoと別起動を確認した。窓は先行と同じ382×146 pt、Controller欄は244×18 pt。保存SGPは先行と全バイト一致し、独立RIFF検査でPChannel 1のPBendとRPN 130の保存値258、日本語のNRPN 999の保存値1895を読み取った。[英語2×](../../local/juce-retirement-dec01/appkit-controller-timed-captions-proof.5qQtVol4/cc-en2/) · [日本語2×](../../local/juce-retirement-dec01/appkit-controller-timed-captions-proof.5qQtVol4/cc-ja2/) · [保存値](../../local/juce-retirement-dec01/appkit-controller-timed-captions-proof.5qQtVol4/cc-audio-summary.json)
- 日本語1×で初回サーフェス作成障害から復旧し、NRPNを保存して別起動した。英語2×→1×→2×では前フレームを保持し、復旧後も数値欄と保存結果を確認した。英語2×の診断PNGは764×236 px。[初回復旧](../../local/juce-retirement-dec01/appkit-controller-timed-captions-proof.5qQtVol4/cc-initial-ja1/) · [倍率変更](../../local/juce-retirement-dec01/appkit-controller-timed-captions-proof.5qQtVol4/cc-resize-en2/) · [診断](../../local/juce-retirement-dec01/appkit-controller-timed-captions-proof.5qQtVol4/cc-diagnostic-en2/diagnostic.png)
- 保存したRPNとNRPNの0〜6,144 tickのWAVは48 kHzで各192,000フレーム。両方とも先行と全バイト一致し、SHA-256は `0b2f1ccb571ab53c779ee9dbc5fb98afb35d521bce854b3456aeed2b92b723ca`。別起動したRPNの実機48 kHz Core Audio callbackで再演奏と2回の停止を照合し、停止後のピークは0だった。[書き出しとCore Audio](../../local/juce-retirement-dec01/appkit-controller-timed-captions-proof.5qQtVol4/cc-audio-summary.json)

Add New CC TrackからJUCEの独立peerを外した。候補と再リンクの `__TEXT,__text` は `84c060ee0c1b3b54328c6f5d1a4b63c99050cc1c4f0eea6641638dc74c53f726`。標準のリンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[リンク監査](../../local/juce-retirement-dec01/appkit-controller-timed-captions-proof.5qQtVol4/linkage/summary.json)

CT2000X8へ候補253ファイルと検証資料729ファイルを保管し、ハッシュと展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-sequence-controller-window-2026-12-04.tsv)
