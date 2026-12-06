# Transportの設定ラベル

Transition、MIDI/Performance、Advanced Echo、Alternate Tempoの共用ラベルをReskia面に接続した。有効状態に応じた色と、単行・改行を含む説明の配置を既存のラベル状態から描く。機器名や演奏条件を変更した後の文字列は既存フォームから受け取る。[実装](../../apps/desktop/src/appearance/TransportOptions.cpp)

先行は `e546ed10…`。署名展開候補の実行ファイルは `8365397b0789c2e79115d16daa25e058acace060c080a946b1a1c83904b1d925`、ZIPは `fe7d5853315e82f9dac947b1f4189cfa38ca22e6efa3a17820539fc6a506da68`。標準160件と比較159件のCTestが通過した。候補一式と検証資料78ファイルのSHA-256、展開アプリの署名を保管先で照合した。[保管台帳](../../local/external-storage/juce-retirement-transport-labels-2026-12-03.tsv)

- 英語2×と日本語1×のTransitionでMarkerの代替位置のラベルを表示し、「拍に合わせる」へ切り替えて説明と無効状態を照合した。Esc後の再表示で既定の境界に戻った。日本語でラベル面の初回作成失敗後に復旧し、試験後に2×へ戻した。
- 英語2×のPerformanceでSoundFont選択の取消し、Number of Voicesの64→63の確定と再表示を確認した。対応する旧 `Transport options labels` の描画呼出しは先行のみで記録した。Advanced EchoとAlternate Tempoの操作は窓のAppKit移行の同じ入口で再試験する。
