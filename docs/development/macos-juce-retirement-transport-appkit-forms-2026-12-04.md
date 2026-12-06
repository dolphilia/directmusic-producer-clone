# Alternate TempoとMIDI収録開始設定のAppKitモーダル

Alternate TempoとSet MIDI Export Start Timeの専用JUCE peerを外した。AppKitが窓・入力・AXを扱い、Reskiaが操作部を描く。右クリックで開く2つのツールバーは、押してから離すまでを元のボタンで処理してからモーダルを表示する。倍率の適用とMIDI収録は既存の演奏処理に渡す。[Alternate Tempo](../../apps/desktop/src/appearance/AlternateTempoWindow_mac.mm) · [MIDI収録開始設定](../../apps/desktop/src/appearance/MidiExportStartWindow_mac.mm) · [ツールバーの入口](../../apps/desktop/src/Main.cpp)

署名済みarm64展開実行ファイルのSHA-256は `c8ba20a6e290ad8d78abdc50c46b35e61a3df59815a42d67c72f9cff86f9c6a9`、ZIPは `8c3801897bd8426197cbc5fe56ca5f02aaee341a83ac49134723742852ace299`。標準ReleaseのCTest 160件と比較構成159件が通過した。[候補とCTest](../../local/juce-retirement-dec01/appkit-midi-start-tempo-signed.lLTMVE/)

## Alternate Tempo

- 英語2×で124.5%を入力し、上下スピンと押し続け、1%と10,000%の上下限、無効値の警告からの復帰、Tab・Shift＋TabとEscを確認した。ボタンを離す処理を変更した候補で、取消しと確定を繰り返しても通常の入口から開けた。取消し後にTempo Modifierへフォーカスが戻り、設定と別起動で倍率 `1.245` を確認した。[英語2×](../../local/juce-retirement-dec01/appkit-midi-start-tempo-proof.F8rBSJdv/tempo-candidate-en2/)
- 日本語1×では初回のサーフェス作成失敗から復旧し、入力、スピン、保存と別起動を確認した。英語2×では先行と候補を別起動して48 kHzで再生した。両方でピーク約0.026239、Stop後のブロックピーク0、経路・外部コールバックの欠落と描画期限超過は各0件だった。[日本語1×](../../local/juce-retirement-dec01/appkit-midi-start-tempo-proof.F8rBSJdv/tempo-candidate-ja1/) · [先行候補の再演奏](../../local/juce-retirement-dec01/appkit-midi-start-tempo-proof.F8rBSJdv/tempo-prior-en2/)

## MIDI収録開始設定

通常の収録先パネルから開き、英語2×ではクリック、Tab・Shift＋Tab、Space、矢印、Returnでの取消しと収録ボタンへのフォーカス復帰を確認した。日本語1×では初回サーフェス失敗から復旧した。日英ともリードインを確定し、別起動の再表示で設定を復元した。取消したProbeに出力はなく、操作前後のProjectは全バイト一致した。[英語2×](../../local/juce-retirement-dec01/appkit-midi-start-tempo-proof.F8rBSJdv/midi-start-candidate-direct-en2/) · [日本語1×](../../local/juce-retirement-dec01/appkit-midi-start-tempo-proof.F8rBSJdv/midi-start-candidate-direct-ja1/) · [別起動](../../local/juce-retirement-dec01/appkit-midi-start-tempo-proof.F8rBSJdv/midi-start-next-candidate-direct-en2/)

英語の先行と日英の候補の3試行は、Core Audioの48 kHzで7.500秒、6,144 tickで終了した。経路・外部コールバックの欠落と描画期限超過は各0件。SMFは4/4のリードイン、6/8への切替と2トラックで、ノートの開始・終了は3,072・3,456・4,224・9,216 tickだった。3本のSHA-256は `f536251449f4d22d37e5c3de02763bb88489c82879c3e281fb2a00293a81b641` で一致した。[SMFの独立照合](../../local/juce-retirement-dec01/appkit-midi-start-tempo-proof.F8rBSJdv/midi-start-results.json)

小節1から始める場合も実際にアプリから収録した。6/8が先頭に入り、ノートは0・384・1,152・6,144 tickの2トラックで、先行と候補のSMFは全バイト一致した。候補ではラジオボタンにフォーカスがある状態のReturn、先行ではOKのマウス操作で確定した。SHA-256は `0fc606a03ad68903c45fe9c8ba0035466b82a4772214cb77f7cf014a17824318`。[小節1の独立照合](../../local/juce-retirement-dec01/appkit-midi-start-tempo-proof.F8rBSJdv/midi-bar-one.json)

## Variationの旧描画を比較構成に分離

同じ標準候補で、内蔵Pattern、独立Pattern／Motif、Waveの `ProducerVariationButton` を専用Reskia面だけで描画する。英語2×の内蔵PatternでVariation 1の切替・Undoと32件の一覧、Waveで切替・Undo、レイヤーのズーム、開閉、48 kHzの再生とStopを照合した。先行 `4a2ae791…` と候補の各状態で、Pattern帯34,816画素とWave帯32,768画素がそれぞれ一致した。切替による第1ボタンの画素変化は両方で確認した。[共用ボタン](../../apps/desktop/src/appearance/ProducerLook.h) · [内蔵Pattern](../../local/juce-retirement-dec01/appkit-midi-start-tempo-proof.F8rBSJdv/pattern-candidate-en2/) · [Wave](../../local/juce-retirement-dec01/appkit-midi-start-tempo-proof.F8rBSJdv/wave-music-candidate-variation/)

独立Motifでは32件のAX、Variation 1の切替と再クリックでの復帰、元のSTPを確認した。切替・復帰の各65,280画素が先行と一致した。[独立Motif](../../local/juce-retirement-dec01/appkit-midi-start-tempo-proof.F8rBSJdv/motif-palette-candidate-recheck-en2/) · [画素比較](../../local/juce-retirement-dec01/appkit-midi-start-tempo-proof.F8rBSJdv/motif-variation-pixels.txt)

再リンクした `__TEXT,__text` は展開実行ファイルと一致した。描画専用41オブジェクトにJUCEヘッダーは0件。標準で `StyleEditor.cpp` のGraphics直接参照が外れ、直接参照のあるコンパイル単位は6から5に減った。標準に残るリンク入力は `juce_graphics` 18と `juce_gui_basics` 5。[リンク監査](../../local/juce-retirement-dec01/appkit-midi-start-tempo-proof.F8rBSJdv/linkage/summary.json) · [コンパイル単位ごとの参照](../../local/juce-retirement-dec01/appkit-midi-start-tempo-proof.F8rBSJdv/linkage/direct-juce-gui-imports.json)

候補253件と検証資料980件をCT2000X8へ転送し、ファイルの全ハッシュと保管側のバンドル署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-transport-appkit-forms-2026-12-04.tsv)
