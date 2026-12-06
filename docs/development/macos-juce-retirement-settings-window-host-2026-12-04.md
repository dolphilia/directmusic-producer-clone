# Settingsの外枠からDocumentWindowを撤去

標準macOS Releaseでは、Settingsの外枠を `Component` とし、所有元・固定寸法・位置保存・閉鎖を `AppKitWindow` へ渡す。初期配置はHelpと共用する。4分類の本文は埋め込みpeerを使い、Reskiaの描画面とAppKitの入力を従来の入口へ接続する。比較構成では `DocumentWindow` を使う。[Settingsの外枠](../../apps/desktop/src/appearance/ApplicationSettings.cpp:684) · [共用配置](../../apps/desktop/src/appearance/AppKitWindow_mac.mm:124)

署名済み展開候補の実行ファイルSHA-256は `1c3b807a801abeb703de27e153f27334f68280b1ff08dd489a05a392d4d5f9a3`、ZIPは `3243fc5bcc014faf9f58e00aa7089ee8dd390f48133a818ff228f9177797c04b`。標準ReleaseのCTest 160件と比較構成159件が成功した。再リンクの実行コードは署名済み展開候補と一致した。`ApplicationSettings.cpp.o` の `DocumentWindow` コンストラクターは比較構成だけにあり、標準でJUCE `DesktopWindow` を直接参照するソース単位は7から6になった。製品リンクには `juce_graphics` 18、`juce_gui_basics` 5オブジェクトがある。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-settings-component-signed.D74Uis/)

`Meter Study.pro` で日英の4分類を開き、Experimental FeaturesでWorkspaceツールバーを有効にして別起動で復元した。英語2×の先行 `99951aa7…` と、初期の `(378,250)`、614×338 pt、移動後の `(426,270)` が一致し、別起動でも同じ位置だった。全窓830,128画素の比較では状態ごとに5,633〜6,036画素に差があり、最大チャンネル差は6だった。SettingsのAudio / MIDIからMIDI/Performance OptionsとEcho MIDI Inputを開き、取消しで階層を戻り、SettingsのCloseで文書へ復帰した。Helpの共用配置も先行と一致した。[配置・画素と別起動](../../local/juce-retirement-dec01/appkit-settings-component-proof.WTVxwJpK/) · [Audio / MIDIの親子窓](../../local/juce-retirement-dec01/appkit-settings-component-proof.WTVxwJpK/signed-settings-child-final-en2/)

日本語900 pt・1×の背景初回失敗から復旧し、診断PNG 614×310 pxを出力した。英語で同じEV2785を2×→1×→2×に変えると、背景失敗時に直前のフレームを保持し、2×復帰後に1,228×620 pxの診断PNGを出力した。[初回復旧](../../local/juce-retirement-dec01/appkit-settings-component-proof.WTVxwJpK/signed-settings-ja1-diagnostic/) · [倍率往復](../../local/juce-retirement-dec01/appkit-settings-component-proof.WTVxwJpK/signed-settings-resize/)

候補264ファイルと検証資料205ファイルをCT2000X8へ保管し、全ファイルのSHA-256と展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-settings-window-host-2026-12-04.tsv)
