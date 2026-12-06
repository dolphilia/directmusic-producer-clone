# SequenceとPatternのNote(s)、Curve ResetをAppKitに直接配置

SequenceとPatternのNote(s)の音名、Velocity、時刻と、Sequenceの拍所属と追加の4欄を浮動AppKit窓に直接載せた。Curve Resetの有効欄、Reset Value、Reset Durationと説明も同じ方式で表示する。どちらも既存の選択編集、履歴と保存を使う。Sequenceのスクロール矢印をアクセシビリティのボタンとして公開した。[Note(s)本文](../../apps/desktop/src/editors/NativeNoteProperties_mac.mm) · [Curve Reset本文](../../apps/desktop/src/editors/NativeCurveResetProperties_mac.mm)

署名・展開したarm64実行ファイルのSHA-256は `ac5b2a1b30c55c45667f6f9a91e921bd33b86d890bcf62cbbb995f8edd66e490`、ZIPは `b54bb112a67acc030bf49bbdf7e1bc2757b2603c3d573a6cc0387409e5f00244`。標準160件と比較159件のCTestが通過した。CT2000X8上で候補265ファイル、Note(s)の資料566ファイルとCurve Resetの資料262ファイルのハッシュ、展開アプリの署名を照合した。標準の描画専用126オブジェクトのJUCEヘッダー依存は0件。製品全体には `juce_graphics` が18入力、`juce_gui_basics` が5入力残る。[保管台帳](../../local/external-storage/juce-retirement-native-note-and-curve-reset-2026-12-05.tsv) · [リンク監査](../../local/juce-retirement-dec01/appkit-native-note-and-curve-reset-signed.LHmlro/linkage/)

## Note(s)

- `Controller Proof.pro` のSequenceで、MIDI Note C→C♯、Velocity 80→96のTab確定、Esc、拍所属、Undo／Redo、別起動を日英で照合した。保存SGP `f452fb933391c8e8d0fea763f2c51ff5a8d34b52bbf28c9c702720e5c30cfa5a` は先行 `2badafef…` と一致した。独立検査で `seqt` のMIDI Note 72→73とVelocity 80→96を確認した。Scroll DownとScroll UpをAXのボタン操作で実行し、PChannel欄が表示範囲に収まり、元の位置へ戻ることを確認した。タブ、追加4欄とスクロールバーの比較範囲は先行と全画素一致し、数値部では179,256画素中41画素に差があった。[画素比較](../../local/juce-retirement-dec01/appkit-native-note-properties-proof.TAH8kn/accepted-note-pixels.txt) · [スクロールと別起動](../../local/juce-retirement-dec01/appkit-native-note-properties-proof.TAH8kn/sequence-accepted-en2/) · [独立RIFF検査](../../local/juce-retirement-dec01/appkit-native-note-properties-proof.TAH8kn/note-riff.json)
- `CC Study.pro` の内蔵PatternでVelocity 88→89をTabで確定し、Esc、Variations/Flagsとの往復、履歴と別起動を日英で照合した。保存SGP `fcce3320cd2ef2ee1acd7a757432c95faebfd8dbe4358c5f0705d71be8171b7e` は先行と一致し、`note` のVelocityだけが変わった。2フォームとも初回と倍率変更の失敗から復旧し、診断PNGを採取した。Patternのタブは先行と全画素一致し、数値部では159,216画素中65画素に差があった。[Patternの拡大・履歴・別起動](../../local/juce-retirement-dec01/appkit-native-note-properties-proof.TAH8kn/pattern-accepted-en2/) · [独立RIFF検査](../../local/juce-retirement-dec01/appkit-native-note-properties-proof.TAH8kn/pattern-riff.json)
- 0〜6,144 tickの範囲WAVは、Sequenceが192,000フレーム、Patternが230,400フレームで先行と全バイト一致した。別プロセスの48 kHz Core Audioで、Sequenceは初回10,382非ゼロフレーム、Patternは初回DLS 6,080フレームを記録した。両素材で再演奏と2回のStop後のピーク0を確認した。[範囲WAVとCore Audio](../../local/juce-retirement-dec01/appkit-native-note-properties-proof.TAH8kn/audio-accepted/)

## Curve Reset

- `Controller Proof.pro` のPBendでReset Value 321→444をEscで取り消し、スピンで322を確定した。Enable Resetを外した状態で数値欄が無効になることと、Undoによる復帰を確認した。日英のタブの復帰、別起動、診断と初回・倍率変更からの復旧を照合した。PatternのCurve(s)・Variations・Resetも往復した。英語2×のReset本文は185,344画素中18画素に差があり、タブは先行 `268da033…` と全画素一致した。[日英と画面比較](../../local/juce-retirement-dec01/appkit-native-curve-reset-proof.J9DOsB/) · [無効とUndo](../../local/juce-retirement-dec01/appkit-native-curve-reset-proof.J9DOsB/reset-toggle-en2/)
- 保存SGP `984ebf35450baa2cd0dc8a8cc4063e913905bba1e78053ebbbfdc0b060e10cc2` は先行と一致した。独立検査ではCurve(s)側のStart Value 0→250とReset Value 321→322を確認した。0〜6,144 tickの範囲WAVは48 kHz・192,000フレームで先行と全バイト一致し、SHA-256は `dd29bd38f602b5583206ab7eeda655a87b6f4ce9f76bedd14c490c08dc259892`。Core Audioで初回14,990非ゼロフレーム、再演奏と2回のStop後のピーク0を記録した。[独立RIFF検査](../../local/juce-retirement-dec01/appkit-native-curve-reset-proof.J9DOsB/curve-riff.json) · [範囲WAVとCore Audio](../../local/juce-retirement-dec01/appkit-native-curve-reset-proof.J9DOsB/audio/)

音響録音・聴取と物理ディスプレイ間の移動は統合試験へ引き継ぐ。
