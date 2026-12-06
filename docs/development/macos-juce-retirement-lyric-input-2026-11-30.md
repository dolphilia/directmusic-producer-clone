# Lyric Propertiesの本文をAppKitへ接続

2026-11-30。英語1280 pt・Retina 2×。`Event Track Study.pro`（`e5eb03951d7a2baecbb377bc9dcd2d1ee485c5fa4e317af46b0dfb3ce02b7cd3`）と `Segment1.sgp`（`6be868fcc3c47b09cbd5cf2e9126fac141cd5e86db2bf8585f980259d6d44e72`）の別コピーを使った。UI設定は `a2bd2538cf35ba8fc63b159d4acba7eccd7f23f86c444014b5a9e8c4af5f8a15`。先行候補は `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。展開したarm64試作 `4beb75bfeb13ad2ce5e310ee50f07ca157245161d4cd1b57845edb518f5b6341`、ZIP `0e64754dd055bd793c12d6ad7114df6a01b472c2b8c4d6eb641b0bc14a376adb` を署名照合した。両候補のAppKit窓とReskiaの共通部品・エディターを有効にし、試作に `PRODUCER_NATIVE_LYRIC_TEXT=1` を加えた。Core Audioの応答待ちを回避するために、両試行はプロセス内で音声デバイスなしを返す診断ライブラリを使用した。[診断条件とハッシュ](macos-juce-retirement-warnings-2026-11-30.md#単一ボタンの提示の追試)

TreeでSegment1を開き、第2小節第2拍の歌詞をクリックしてF11を押した。AppKitのフィールドエディターが選択・キャレット・IMEを、既存の `lyric.text` コマンドが文書と履歴を更新する。英語の仮入力と選択をEscで戻し、Cycle Lyricsで2件目を選んだ。空欄をReturnで確定してTabでStart Time Barへ進み、フォーカスを外すと `Empty` が表示された。空欄の保存値は `3f8871c6472f1595e1f32c007b4825d8f9760fefa8a32a1dc6294db29e9a7a5d`。Undoは入力と全バイト一致した。`Lyric B Revised` に更新して保存・Undo／Redo・別起動を確認した。両候補の保存は `be6fdae4fc7fb017589a66ea0565ec6931ba80648d4397cb05a16740e9559b59`。独立したRIFF読取りで2件目の `lyrn` だけが変わり、論理位置3840、物理位置3841、1件目とTimingを保持した。[既存の操作列](macos-reskia-lyric-input-2026-11-29.md) · [入力と既存コマンドの接続](../../apps/desktop/src/editors/ProducerProperties.cpp)

別コピーでローマ字入力から「日本語」に変換し、候補を表示してEsc、再入力して変換を確定した。TabでStart Time Barにフォーカスを移したときの文書確定と、保存・Undo／Redo・別起動を照合した。先行候補と試作で保存SGPは `4c7de2f73d3340ddd0536fb5a10e2c3dfa2e1ba21d469944a96ca93d979d9461`。変換中のAX範囲幅は両方44 ptで、矩形は先行候補 `(1003, 223, 44, 11)` pt、試作 `(1001, 222, 44, 13)` pt。入力ソースを試験前へ戻した。

Lyric TextのAX外縁は先行候補の17 pt高に対し、AppKitの補助枠を含む `(998, 221, 290, 19)` pt。22,040画素のRGB差は選択8,196、キャレット7,757、空欄4,531画素。初回試作で文字とフォーカス枠の差を確認し、ベベルをReskiaへ接続した後継候補 `a3fec159…` を構成した。

編集前後の0〜11,520 tickの範囲WAVを両候補で書き出した。48 kHz・stereo・16-bit・360,000フレーム、4本とも `01ccd743427bf7e2bf9cafe719ace6b4da13c8ee98889d132abd32839b152fb9`。通常のCore Audio実機で3841 tickの歌詞通知を再確認する必要がある。先行記録は診断を挟まない実機での通知と再生を含む。[先行候補の通知とWAV](macos-reskia-tempo-meter-integration-2026-11-30.md#lyric本文の入力空欄通知)

証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/lyric-native-tests/` の `*-no-device/`、`*-japanese/`、`no-device-comparison.json`、`pixels.json`、`lyric-audio/verified.json`。Releaseの全160 CTestが成功した。
