# StyleのSeed Variations本文をAppKitに直接配置

Style Track PropertiesのSeed Variationsを浮動AppKit窓に直接載せた。Enable、Generate New Seed、Edit Seedを既存のSeed編集と履歴に接続した。Edit Variation Seedは同じ浮動窓を親にするAppKitシートで、確定・取消しの後はEdit Seedへ戻る。[本文](../../apps/desktop/src/editors/NativeStyleSeedProperties_mac.mm) · [保存と履歴](../../apps/desktop/src/editors/ProducerProperties.cpp)

展開アプリのarm64実行ファイルのSHA-256は `9e93290f56e0e3089d214c870dfa1a3b6e54b3d50dddf4030950a31d1ca937ba`、ZIPは `415df7d3bb0483160fc9b248aa1d8b66e86901707a0e70e2622dc100345e672f`。標準160件、比較159件のCTestが通過した。[候補と保管台帳](../../local/external-storage/juce-retirement-native-style-seed-pane-2026-12-05.tsv)

- `Project2.pro` の `Segment2.sgp` でEnableのオン／オフ、両ボタンの有効状態、4,294,967,295の保存と別起動を確認した。英語2×のAX矩形と両ボタンの画素が通常・無効の両方で先行と一致した。Enableの部分は最大11のRGB差があった。保存SGPは先行と全バイト一致し、`psrd` は4,294,967,295と有効1を格納した。[英語2×と別起動](../../local/juce-retirement-dec01/appkit-native-style-seed-pane-proof.NpOa1I/accepted-en2/)
- 日本語1×でEscと初回エラー後の診断PNG、同じ画面での2×→1×→2×の前フレーム保持と復旧を確認した。先行の移行候補 `5432a547…` では0と4,294,967,296が拒否され、入力欄へのフォーカス復帰と取消しを確認した。[日本語](../../local/juce-retirement-dec01/appkit-native-style-seed-pane-proof.NpOa1I/final-ja1/) · [倍率変更](../../local/juce-retirement-dec01/appkit-native-style-seed-pane-proof.NpOa1I/final-resize/) · [無効値](../../local/juce-retirement-dec01/appkit-native-style-seed-pane-proof.NpOa1I/native-invalid-en2/)
- 再生成後の `psrd` とシートに表示した値が一致し、Undoと保存で元のseed 1に戻った。StylePlayerで生成した `Retirement Style Proof.sgp` では3項目が無効になり、押下後も画面とProjectのハッシュを保持した。[再生成とUndo](../../local/juce-retirement-dec01/appkit-native-style-seed-pane-proof.NpOa1I/random-undo-en2/) · [生成済み文書](../../local/juce-retirement-dec01/appkit-native-style-seed-pane-proof.NpOa1I/generated-en2/)
- 同じ上限seedを格納する発音用の `External-after.pro` で、48 kHzの範囲WAVが先行と全バイト一致した。192,000フレームのうち159,760フレームに信号があり、Core Audioは初回6,000フレームのDLS発音、再演奏と2回のStop後のピーク0を記録した。[範囲WAVとCore Audio](../../local/juce-retirement-dec01/appkit-native-style-seed-pane-proof.NpOa1I/audio/)

標準の描画専用119オブジェクトのJUCEヘッダー依存は0件。製品全体には `juce_graphics` 18入力、`juce_gui_basics` 5入力が残る。音響録音・聴取、物理ディスプレイ間の移動は統合試験へ引き継ぐ。[リンク監査](../../local/juce-retirement-dec01/appkit-native-style-seed-palette-signed.zBT58q/linkage/)
