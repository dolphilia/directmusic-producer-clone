# Designerの通知とWave・Scriptの表示専用ラベル

AudioPath、ToolGraph、Containerの通知と、Wave・Scriptの表示専用ラベルを共用のラベル状態とAXへ接続した。各画面のReskia面が既存の位置・余白・文字高で描く。標準でJUCEの `Label` を直接生成する翻訳単位は、候補 `19736085…` で11から9へ、Wave・Scriptを含む候補 `26d5d238…` で9から7へ減った。各候補で標準160件と比較159件のCTestが通過した。後者の描画専用63オブジェクトのJUCEヘッダー参照は0件。標準リンクには `juce_graphics` 18件、`juce_gui_basics` 5件が残る。[共用ラベル](../../apps/desktop/src/appearance/NativePropertyControls.h) · [Designerの通知](../../apps/desktop/src/appearance/NativeDesignerControls.h) · [署名・CTest・監査](../../local/juce-retirement-dec01/appkit-wave-script-notices-signed.rDfmwx/)

ToolGraphでは未知クラスのToolを選択してDesignerの英文通知とAXを確認した。列のダブルクリックからTool Propertiesを開き、PChannelの変更をEscで取り消してからPChannel 2を確定し、保存と別起動を照合した。TGPは先行と同じ `91102052b844218cdb2f34681cd9d71794d718d33d4994360f8f85b26341a5a5`。AudioPathのルート接続解除、取消し、保存と履歴では、保存AUPが先行と同じ `dd34dc4782b64317352dea90f85e50301a3a6718b6fd4adc573cdb66e18eb2a1` だった。Containerの通常操作は同候補の独立窓試験で照合した。[ToolGraph](../../local/juce-retirement-dec01/appkit-designer-notice-controls-proof.uAVF9Y/candidate-notice-native-sheet-en2/) · [AudioPath](../../local/juce-retirement-dec01/appkit-audiopath-notice-proof.IfF3tI/) · [Container](macos-juce-retirement-container-files-appkit-window-2026-12-04.md)

Waveは `Stereo.wvp` のWave Toolsを日英で開き、ズームで表示範囲が0〜24,000フレームへ移ること、保存前の入力ファイル一式を保持したことを確認した。英語2×のズーム前後では、各4,034,560画素中12,782画素に差があり、最大RGB差は4だった。Scriptは `Script Audition Proof.pro` の初期化、変数の取消しと確定、RunとMessage Windowを日英で再試験した。英語の見出しを含む3状態は各60,480画素が先行と一致した。英語の48 kHz試聴では非ゼロ46,368フレームを計測し、配送欠落・外部callback欠落・期限超過は0件だった。日本語1×でサーフェスの初回障害から復旧した。両言語の操作でProject一式を保持した。[Wave・Scriptの画素と試験](../../local/juce-retirement-dec01/appkit-wave-script-notices-proof.rFrInu/)

候補と検証資料をCT2000X8へ保管し、SHA-256と展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-designer-labels-2026-12-04.tsv)
