# Transportのグループ枠

メトロノーム、Transition、MIDI/Performance、Secondary Auditionのグループ枠と見出しを、プロパティで使用しているReskia描画へ接続した。既存の部品とAXが操作とフォーカスを扱う。[共用の枠](../../apps/desktop/src/appearance/ProducerLook.cpp) · [Transportの設定](../../apps/desktop/src/appearance/TransportOptions.cpp) · [Secondaryの試聴設定](../../apps/desktop/src/appearance/SecondaryToolbar.cpp)

先行は `ec296d4d…`。署名展開候補の実行ファイルは `e546ed101c87323bf4fb19a7e2cfc066006fd0f59620e5ed2cb5d87e09c28136`、ZIPは `8aa0e486cac113a46df13763993ff31bb8ab693c236eb4f25f97317f74bb87d4`。標準160件と比較159件のCTestが通過した。候補一式と検証資料162ファイルのSHA-256と展開アプリの署名を保管先で照合した。[保管台帳](../../local/external-storage/juce-retirement-transport-group-frames-2026-12-03.tsv)

- 英語2×で4画面を通常の入口から開いた。メトロノームでは選択、左右キー、取消し、確定と別起動を確認した。Transitionでは既定境界から選択可能な状態へ切り替え、Esc後の再表示で既定のチェックを確認した。PerformanceではBrowseとCancel、Number of Voicesの64→63、確定後の再表示を照合した。浮動Secondaryから試聴設定を開き、Esc後にスロット7件を確認した。対象の旧 `Property group frames` 描画呼出しは先行のみで記録した。
- 日本語1×でTransitionと浮動Secondaryのグループ枠に初回サーフェス作成失敗を注入した。同じ起動で描画が復旧し、両画面の取消しとSecondaryの件数の別起動を確認した。試験後に2×へ戻した。
