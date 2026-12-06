# 標準版のアプリケーションコマンドを分離する

2026-12-05、段階6b。標準版のメニュー、既定ショートカット、Settingsのショートカット表、WaveとDLSのPCMボタンを製品側の `NativeApplicationCommands` へ接続した。コマンドの実行可否を実行時に読み、メニューやボタンから遅延実行する時点でも再確認する。比較版はJUCEのコマンド管理とキーマップを使う。標準版の編集部品から届くキーはJUCEの入力型で受け取る。[コマンドとボタンの実装](../../apps/desktop/src/appearance/NativeApplicationCommands.cpp) · [メニューの接続](../../apps/desktop/src/appearance/MenuModel.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `e7f61b42ab1d8131fd60baa46606c6c25ce7914df665335ca03c55939a6ddbf0` |
| 署名済みZIP | `68a96fb056be6e7cfa4a56ea0393245cc4633f8b3931c51b924aeaf2b733176e` |
| 監査用再リンクと署名済み実行ファイルの `__TEXT,__text` | `170d98f3e8a670cd9e13022e6571ab39bdecdcf896f05ba5b26acdd7156ef489` |

英語2×と日本語1×のシステムメニュー、サブメニューからのVariation切替、Settingsとファイル選択の開閉、英語の主窓メニューとCommand＋E、変更を保留した文書の終了確認を照合した。Settingsの英語ショートカット表では、初期、上下キー、Home、Endの5状態で各16個のAXセルの文字が先行候補と一致した。旧座標に基づくShortcut列のメニュー試験は先行・候補の両方で同じ待機条件に達しなかった。[メニュー操作とSettingsの照合](../../local/juce-retirement-dec01/appkit-native-application-commands-proof.Np6fLe/) · [ショートカット80セル](../../local/juce-retirement-dec01/appkit-native-application-commands-proof.Np6fLe/settings-command-cells.txt)

WaveのPCMボタンでCut、Undo、Redo、Pasteと保存を照合した。Cut後とPaste後の保存WVPは先行候補と全バイト一致した。DLSのPCMボタンでもCut、挿入位置の入力、Pasteを確認し、PCMを戻したDLPはループ編集直後の保存結果と一致した。DLSループの別起動と48 kHzのCore Audio試聴・停止を照合した。[Waveの保存ハッシュ](../../local/juce-retirement-dec01/appkit-native-application-commands-proof.Np6fLe/wave-pcm.sha256) · [DLSの操作とCore Audio](../../local/juce-retirement-dec01/appkit-native-application-commands-proof.Np6fLe/dls/dls-pcm-en2-verified/)

標準ReleaseのCTest全160件、比較構成の全159件が通過した。製品コンパイル出力81オブジェクトから `ApplicationCommandManager`、`ApplicationCommandTarget`、`KeyPressMappingSet` への直接参照は0件。製品側リンク入力74オブジェクトの監査対象の描画・文字・画像への直接参照も0件で、描画ライブラリ140オブジェクトのJUCEヘッダー依存は0件。編集コンポーネントと入力で `juce_graphics` 18、`juce_gui_basics` 5オブジェクトを引き継ぐ。候補268ファイルと操作記録511ファイルのSHA-256、展開アプリの署名を照合してCT2000X8へ保管した。[候補とCTest](../../local/juce-retirement-dec01/appkit-native-application-commands-signed.AfKpjj/) · [コマンドの直接参照監査](../../local/juce-retirement-dec01/appkit-native-application-commands-signed.AfKpjj/linkage/direct-juce-command-imports.json) · [アーカイブ台帳](../../local/external-storage/juce-retirement-native-application-commands-2026-12-05.tsv)
