# 共用ダイアログボタン

標準の `ProducerDialogButton` が表示する通常の文字、枠、押下・既定・無効状態、フォーカスを共用Reskia描画へ移した。アクションとAXは既存のボタンが扱う。個別アイコンを `paintLabel` コールバックで描く入口は共用アイコンの移行に引き継ぐ。[実装](../../apps/desktop/src/appearance/ProducerLook.cpp)

先行は `a57a1d6a…`。署名展開候補の実行ファイルは `79dfc33de97dab9f69fcd613f73e8f85ff6b14b8de2b7c366e5c01a6034fb07a`、ZIPは `60a73b144c3193ff12fb8fda2ee80654f8059c0bc1d2a5352feca5b53a991140`。標準160件と比較159件のCTestが通過した。候補一式と検証資料169ファイルのSHA-256、展開アプリの署名を保管先で照合した。[保管台帳](../../local/external-storage/juce-retirement-dialog-buttons-2026-12-03.tsv)

- 英語2×ではSettingsのShortcutsにある無効なAssign、Closeの押下、TabとSpaceでの閉鎖を試験した。一般、押下、Shortcutsの先行との画面差は1228×676 pxの領域で順に6,711、6,671、8,912画素だった。Settingsの操作で通った旧 `Dialog buttons` 描画は先行のみで記録した。日本語1×でボタン面の初回作成失敗を注入し、復旧後にTabとSpaceで閉鎖できた。試験後に2×へ戻した。
- 英語2×でPerformanceのBrowseから開くSoundFontパネルを取り消し、親のCancelから戻った。次の表示で既定SoundFontを確認した。Number of Voicesを64から63に減らし、OKを押した後の再表示に63が反映された。
