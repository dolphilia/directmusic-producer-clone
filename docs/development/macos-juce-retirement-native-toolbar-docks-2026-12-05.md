# 主窓のツールバードック枠と取っ手をAppKitへ移行

2026-12-05。段階6b。全11ツールバーについて、主窓のドック枠とドラッグ入力をAppKitに移し、ベベルをReskiaで描く。標準構成のドック位置と各バーの寸法は、JUCEコンポーネントを使わずに管理する。ドラッグ中はAppKitでEscを受け、元のフォーカスを保つ。ツールチップは各AppKit操作部が提示し、旧JUCE部品向けの `--snapshot-toolbar-tooltip` は削除した。[AppKitのドック枠](../../apps/desktop/src/appearance/NativeToolbarDockFrame_mac.mm) · [ドック位置の管理](../../apps/desktop/src/Main.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `7557851ff12da49b6d83d3dfeff3d39714c04cd0b6f55d4a060af980de9215c3` |
| 署名済みZIP | `2b78b1c0e32be45011a56a907434240f853d863bb90086e767e6ba9a2672d730` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

`Windows Focus Baseline.pro` の英語2×で、StandardとTransportの取っ手、ドラッグ像、Esc、浮動、上段と下段への再ドックを照合した。ドラッグ像の位置と寸法、再ドックした行・位置は先行と一致した。両ツールバーとも、浮動時の埋め込みpeer診断は `false` だった。別起動で行と位置を復元し、入力Projectのハッシュは試験前後で一致した。[Standard](../../local/juce-retirement-dec01/appkit-native-toolbar-docks-proof.OmZ7UQ/fixed-standard-en2/) · [Transport](../../local/juce-retirement-dec01/appkit-native-toolbar-docks-proof.OmZ7UQ/fixed-transport-en2/)

日本語1×では900×610 ptで枠の初回描画失敗から復旧し、同じ操作を再試験した。初回候補ではリサイズで高さが変わると、ローカル矩形が同じバーのAppKit座標が更新されなかった。修正候補で配置直後の有効なAX座標とドラッグを確認した。英語1×ではドラッグ像の初回描画失敗から復旧した。同じ候補でTimelineの選択表示と48 kHzのCore Audio再生・即時停止を確認し、欠落と描画期限超過は0件だった。[日本語・枠の復旧](../../local/juce-retirement-dec01/appkit-native-toolbar-docks-proof.OmZ7UQ/fixed-standard-ja1/) · [ドラッグ像の復旧](../../local/juce-retirement-dec01/appkit-native-toolbar-docks-proof.OmZ7UQ/fixed-transport-en1/) · [再生と停止](../../local/juce-retirement-dec01/appkit-native-toolbar-docks-proof.OmZ7UQ/docked-editor-playback-en2/)

標準ReleaseのCTest全160件と比較構成全159件が通過した。展開アプリの署名と再リンクの `__TEXT,__text` を照合した。描画専用90オブジェクトのJUCEヘッダー参照は0件で、標準リンクには `juce_graphics` 18オブジェクトと `juce_gui_basics` 5オブジェクトが残る。候補265件と証拠394件をCT2000X8に保管し、ハッシュと展開アプリの署名を照合した。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-native-toolbar-docks-fixed-signed.BAgTSj/) · [外部保管台帳](../../local/external-storage/juce-retirement-native-toolbar-docks-2026-12-05.tsv)
