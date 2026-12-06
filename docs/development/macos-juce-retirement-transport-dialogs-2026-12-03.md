# Transport設定のAppKit窓

Transition Options、MIDI/Performance Options、Advanced Echo、Metronome Options、Alternate TempoをAppKitが所有する窓へ移した。背景は入力peerの背後の共用Reskia面で描く。モーダルの前面化後にAppKitの親子関係を確かめ、閉じる操作を既存の確定・取消し処理につなぐ。背景の色と障害診断を型で指定し、既存の7か所は透明な入力peerを明示する形にそろえた。[Transport設定窓](../../apps/desktop/src/appearance/TransportOptions.cpp) · [AppKit窓](../../apps/desktop/src/appearance/AppKitWindow_mac.mm)

先行は `8365397b…`。署名展開候補の実行ファイルは `863d7a912b75290e365e450900a5f81edc72c26bf1c58c2acdbfbecd8de699f0`、ZIPは `b9886add451e88a2f710780fa0150c022c806c166657428f824cd396a2fc5ea5`。標準160件と比較159件のCTestが通過した。候補一式と検証資料198ファイルのSHA-256、展開アプリの署名を保管先で照合した。[保管台帳](../../local/external-storage/juce-retirement-transport-dialogs-2026-12-03.tsv)

- 英語2×でPerformanceからAdvanced Echoを開いて取消し、SoundFontパネルの取消しから親の設定に戻った。64→63 Voicesの確定後に再表示して値を照合した。メトロノームの選択と取消し・別起動、TransitionのMarkerと「拍に合わせる」の取消しも確認した。
- Alternate Tempoで124.5%を確定した。119%への変更を取り消した後も、再表示と別起動で124.5%だった。設定XMLの倍率は `1.245`。日本語1×のTransitionは背景の初回作成失敗から復旧し、操作後に2×へ戻した。
- 浮動Secondaryでリサイズと親窓追従、Escと別起動を再試験した。Timeline、DLS、Wave、Style、ChordMap、AudioPath、Container、ToolGraph、Scriptの診断PNGは先行と全バイト一致した。対象窓の通常試行で旧背景描画の呼出しは0件だった。
