# MIDI/Performance OptionsとAdvanced Echoのコンボ

2026-11-30。MIDI入出力、Echo MIDI Input Device、Audio Output、Input monitoring、Default SynthesizerとAdvanced Echoの機器欄を固定Reskiaの専用NSViewとAppKitの候補パネルへ移した。`DeviceField` の既存のIDと設定、`None`、`Same as MIDI Input`、保存済みで見つからない機器の表示、Synthesizerの無効行を各欄の同じ入力経路から扱う。親とAdvancedのOK／Cancel、Core MIDIとCore Audioの設定は従来の処理に渡す。[実装](../../apps/desktop/src/appearance/TransportOptions.cpp) · [旧表示の採取](macos-juce-retirement-metronome-note-combos-2026-11-30.md#midi-performance-optionsの再開用比較)

| 候補・素材 | SHA-256 |
| --- | --- |
| 旧欄と一覧の展開実行ファイル | `3391eb8140c6adf953d3a22243ce89f668ee3999b6b6bb4c564153b912ac80e7` |
| 専用欄と一覧の展開実行ファイル | `d476cf41087e48673eae6a1362391c87d2675a5b0cf9c7b6a7df4739d4f91cdf` |
| 同候補のアドホック署名ZIP | `eafd041b6db56a53aeb0e40093f94e740872984fcc0f6fbf319eebbf0ca2c398` |
| 同梱 `libreskia.dylib` | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Count Study.pro` | `e80b914e25e99d99ddefef4e7da7806fa2647c4aaa4363e2124011c657102440` |

標準Releaseの全160 CTestと比較構成の全159 CTestを実行し、空の場所へ展開したarm64候補の署名を照合した。Projectの別々の作業コピーを `--open`、`--ui-settings`、`--monitor-probe` で開き、AppKit窓・外枠と固定Reskiaを有効にした。機器を列挙しない診断設定を両候補に適用した。機器と方式の候補試験では作業用設定に不在MIDI入出力とAdvancedのEcho行2、内蔵Synthesizerの指定を追加した。保存・別起動の試験は別の作業コピーで通常の設定から実行した。素材と設定のSHA-256は各試行の `input.sha256` と `settings.sha256` にある。

## 通常操作と設定の復元

1. MIDI/Performanceボタンから設定を開く。保存済みで見つからないMIDI入出力の表示を照合した。Inputを開いてEscで元の不在表示に戻り、フォーカスが元の欄に戻った。Outputを `None` に切り替えるとOutput Portが無効。Echo MIDI Input Deviceで `Same as MIDI Input` を表示し、取消し後も維持された。Audio Outputは `System Default` の一覧を開いてEscで閉じた。
2. Input monitoringで `MIDI Thru` を確定した。Default Synthesizerを開き、内蔵Synthから下矢印とReturnで3件の無効なWindows用候補を飛ばしてGeneralUser GSを確定した。再表示して次のSoundFont候補を選ぶとBrowseが有効になる。Advancedの行1は同一入力、行2は不在の保存済み機器。行2を `None` にしてAdvancedを取り消し、親も取り消した。再表示で元の不在MIDI Outputと `Internal synth` を確認した。旧候補の `Combo popup items` に対応する操作は、新候補では `Classic combo menu: dedicated Reskia NSView in AppKit panel` を記録した。
3. 通常の設定を持つ別の作業コピーで `MIDI Thru` を選択してOKで閉じた。両候補で保存された `echoMode="2"`、設定を読み込んだ別起動で `MIDI Thru`、Projectと参照ファイルの全バイト一致を確認した。

## 配置、復旧、残る機器試験

英語1280 ptと日本語900 ptの1×／2×で設定を開き、両候補を同じ画面幅から比較した。2×のInput monitoring一覧は112×35 pt、Default Synthesizerは250×74 pt、Advancedの行2は226×24 pt。旧候補のAX行から求めた比較領域は左右各1 pt広いので画面座標を揃えて比較した。Input monitoringは2,825／15,680画素、Synthesizerは12,650／74,000画素、Advancedの行2は3,684／21,696画素に差があった。重なり、クリックによる確定と取消し、無効項目のキー送りは同じ操作列で確認した。独立窓の画面PNGと一覧を採取した。アプリ内診断の独立窓は外枠の段階で扱う。

欄と一覧の初回失敗から復旧し、親の取消しまで試験を繰り返した。Input monitoringのAppKit状態表示をPNGで採取した。さらに同じ画面の2×→1×→2×でInput monitoringとDefault Synthesizerの一覧を開いたまま作成失敗を起こし、前フレームの保持、再描画、MIDI Thruの確定・保存を確認した。更新候補でMetronomeの両方の一覧とフォーカスも再試験した。MIDI Thruの設定を保存した別起動から書き出した0–4,608 tick、48 kHzの固定範囲WAVは両候補で全バイト一致。144,000フレーム、SHA-256 `6a1992bcc42617b04179207ffb45c0f34425a8b48d6ed41ceb56fd264e5b192a`。Core AudioとCore MIDIの実機の機器切替、通常再生とEchoの配送、物理ディスプレイ間の移動は再試験する。[先行の実機試験](reconstruction-gui-transport-options-2026-11-12.md)

外部証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/` の `perf-old-complete/`、`perf-reference/`、`perf-native/`、`perf-candidate-*`、`perf-scale-checked/`、`perf-combo-pixels.txt`、`performance-choices.zsh`。Releaseと署名のログは `midi-performance-combos-native/` にある。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md#juce描画退役の依存追跡段階0)

## Settingsの再開用比較

候補 `d476cf41…` の `Count Study.pro` からCmd＋コンマでSettingsを開いた。Generalの `Display language:` では一覧をEscで閉じてEnglishを保持し、Experimental Featuresでは縦表示を有効にして `Initial playback display:` でPage Turnを選んだ。Generalに戻り日本語を選択して閉じた。別起動の「設定」で表示言語の日本語、縦表示の有効、「ページ送り」を照合した。設定は言語3、縦表示1、初期再生方式2。Projectは前後で全バイト一致した。外部証拠の `settings-list-reference/` に一覧・AX・設定・別起動の結果があり、`settings-choice-baseline.zsh` から再現できる。
