# 統合受入の物理画面と音響収録の機器確認

MacBook Proの蓋が閉じており、アクティブな物理ディスプレイはEV2785の1台だった。EV2785は3840×2160 pxで1920×1080 pt、60 Hz。Macの内蔵画面との移動は、蓋を開いて両画面をアクティブにするか、倍率が異なる別の物理画面を接続して実施する。[機器と蓋の状態](../../local/juce-retirement-dec01/appkit-pattern-length-acoustic-proof.XUWe0qoP/)

参考試験では候補 `82b24a52…` と17小節のPatternを使い、内蔵マイクの利用許可がある状態で48 kHz・モノのWAVを8秒収録した。内蔵スピーカー向けCore Audioのコールバックには再生・再演奏の信号があり、両Stopのピークは0だった。マイク側の384,000サンプルはすべて0だった。AppleによるとAppleシリコン搭載のMacノートは、蓋を閉じると内蔵マイクをハードウェアで切断する。この条件の収録は、配布候補の音響受入へ引き継ぐ。[収録とコールバックの記録](../../local/juce-retirement-dec01/appkit-pattern-length-acoustic-proof.XUWe0qoP/summary.json) · [Appleの内蔵マイク仕様](https://support.apple.com/en-gb/guide/security/secbbd20b00b/1/web/1)

再試験では両方の物理画面の解像度・倍率を記録し、同じ署名済み展開候補の主窓、浮動Properties、Helpを往復させて再描画と入力を照合する。内蔵マイクを使うときは蓋を開いた状態で入力機器と音量を確認し、再生前から停止後までマイクで収録する。聴取で発音・停止・再演奏を確認し、同じ区間のCore Audioログと範囲WAVを記録する。[統合受入の判定](../plans/macos-juce-rendering-retirement-plan.md#配布候補の判定)

機器確認と予備収録をPattern Lengthの検証資料と一緒にCT2000X8へ保管し、SHA-256を照合した。[保管台帳](../../local/external-storage/juce-retirement-pattern-length-modal-2026-12-04.tsv)
