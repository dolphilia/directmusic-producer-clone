# ツールバーの表示欄とMIDI収録の破棄ボタン

標準のCPU・発音数・メモリ・遅延とWAV／MIDI出力先は、ステータスバーと同じ読み取り専用の表示コンポーネントを使う。JUCEラベルを外し、既存のReskia描画、読み取り専用AX値、ツールチップを引き継いだ。Discard MIDI TakeはPropertiesと書き出しで使う共用Reskiaボタンへ移した。[実装](../../apps/desktop/src/Main.cpp)

署名済みarm64展開候補 `1ee35c45333eb8f44023e428c147014457ebc1a91abf54983e1b06f5f9456820`。ZIPは `c84655434bcd02dceb6aafbcd613c1b8b24e83adf1a6683fcb883baa032d88c8`。標準160件と比較159件のCTestが通過した。描画専用59オブジェクトのJUCEヘッダー参照は0件、標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[署名候補とリンク監査](../../local/juce-retirement-dec01/appkit-toolbar-readouts-and-midi-discard-signed.5vLkHn/) · [外付け保管台帳](../../local/external-storage/juce-retirement-toolbar-readouts-and-midi-discard-2026-12-04.tsv)

英語2×で発音数1→2とReset、WAV・MIDIの出力先を設定した。Reset後の発音数・メモリ・遅延と各出力先のAXと58,128画素は先行と一致した。メモリ表示の直下に幅510 pt・高さ19 ptのツールチップを確認した。日本語1×は初回描画面の失敗から復旧し、48 kHzの再生とResetを確認した。[先行との比較](../../local/juce-retirement-dec01/appkit-toolbar-readouts-and-midi-discard-proof.BmtcNk/comparison.txt) · [ツールチップ](../../local/juce-retirement-dec01/appkit-toolbar-readouts-and-midi-discard-proof.BmtcNk/candidate-readouts-tooltip-en2/) · [日本語の初回復旧](../../local/juce-retirement-dec01/appkit-toolbar-readouts-and-midi-discard-proof.BmtcNk/candidate-readouts-fault-ja1/)

MIDIを待機させ、48 kHzの再生中に収録へ進んだ後、Discard MIDI Takeを押した。両候補で `MIDI capture cancelled` を表示し、演奏は継続した。出力先にMIDIや一時ファイルはなく、Stop後のピークは0だった。外部コールバック欠落とレンダー期限超過は0件だった。[MIDI収録、破棄、停止](../../local/juce-retirement-dec01/appkit-toolbar-readouts-and-midi-discard-proof.BmtcNk/candidate-readouts-midi-en2/)
