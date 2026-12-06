# ChordMapのConnection PropertiesとChordmap Propertiesの描画退役

2026-12-02（日本時間）、段階2。標準構成の浮動Propertiesは、接続の枠、ラベル、スピン、ChordmapのEdit Modeの枠とラジオを直接Reskiaで描き、AppKitに提示する。接続の数値入力は共用 `PropertyNumberInput`、Chordmap Nameは `ClassicTextInput` を使用する。既存のタブ、接続選択、Edit Mode、フォーカスの順番、文書の変更・履歴を引き継いだ。[Connection Properties](../../apps/desktop/src/editors/ProducerProperties.cpp#L1790) · [Chordmap Properties](../../apps/desktop/src/editors/ProducerProperties.cpp#L1951)

## 候補と素材

先行候補はChord/Scaleを移行した `368c37d4…`。候補と試行ごとに別の作業コピーを用意した。標準ReleaseのCTest 160件と比較構成159件が通過した。署名済みZIPを空の場所へ展開し、arm64と署名を確認した。[候補とハッシュ](../../local/juce-retirement-dec01/chord-connection.gpPp4c/sha256) · [標準CTest](../../local/juce-retirement-dec01/chord-connection.gpPp4c/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/chord-connection.gpPp4c/compat-ctest.log)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `ab3bbb951c881a438aebc18692f111e42a7f3b497bd2f11f48d66f66a15225f7` |
| 署名済みZIP | `7595293bf209c0e65109870ee5c07ac3b38c1089d838ede1bc67f983f29240ce` |
| 入力 `StylePlayer Proof.pro` | `0bfb8ef30a4809a1c4251321ff568c3e4bb277f6dd4678e1565ac27046b99534` |
| 入力 `C to G.cdp` | `88d857742de89268ca45880d2544072e3895e472aa62427c3d07ff549d294ff7` |

## 固定・可変モードと保存

`StylePlayer Proof.pro` の `C to G.cdp` を開き、Chord Pathの `1CM Connection 1` を選んでF11を押した。固定モードでWeight 75を表示し、Min／Max Beatsは入力・スピンとも無効だった。Weightへの100の入力をEscで取り消し、上限を超える101をReturnで確定すると75へ戻った。パス内の空白からF11でChordmap Propertiesを開き、名前の入力を取り消した後に `接続の和声` を確定し、Edit ModeをVariableに変更した。[操作手順](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/connection-full.py) · [英語のスクリーンショットとAX](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/native-en/)

可変モードでMin 1、Max 8を確認した。Minの上ボタンは押下中に1を保持し、放すと2へ進んだ。Min 9とMax 1は確定時に元の値へ戻った。Weightを84に入力してTabで確定し、フォーカスはMin Beatsへ移った。Min 3とMax 6を確定し、UndoでMax 8、Redoで6へ戻った。保存後、別プロセスで名前・Variable・Weight 84・Min 3・Max 6を復元した。[数値欄のTab](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/native-en/tab-from-weight.focused) · [再起動の接続値](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/native-en/restored.ax) · [再起動の名前とEdit Mode](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/native-en/restored-mode.ax)

保存した `C to G.cdp` は先行と全バイト一致し、SHA-256は `4cdce2a141402034397a0dfe41cdc6798373649b25e91c13ddd515d05a78a7a0`。独立RIFF検査では、UTF-16の名前、Variableを示す `mcem`、節点1→2の接続の75・8・8から84・3・6への変更を確認した。接続先・フラグ・調設定と他のチャンクを保持した。[独立RIFF検査](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/verify-connection-riff.py) · [検査結果](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/connection-riff.txt)

## 表示とアクセシビリティ

英語1×／2×で、タブ、スピンとラジオの矩形、値と有効状態を先行候補と照合した。AppKitの数値欄はベベルから各辺1 pt内側にあり、名前欄のAX矩形は先行の各辺1 pt外側だった。2×の固定モードの本文210,000画素中8,406、可変モードの本文で7,909、Chordmapの固定モードの本文で2,995にRGB差があった。入力文字と枠の画素差、スピンの押下状態を記録した。[AXと画素の比較](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/english-pixels-ax.txt) · [接続の診断PNG](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/native-en/diagnostic.png)

日本語900 ptでも1×／2×の配置を照合し、固定・可変の編集、履歴、保存と別起動を確認した。日本語IMEでChordmap Nameに未確定の `あこ` を表示し、Escで `C to G` へ戻した。取消し後に素材一式のSHA-256を検査し、試験前の入力ソースを復元した。日英の保存CDPは先行を含めて全バイト一致した。[日本語の画素とAX](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/japanese-pixels-ax.txt) · [変換中](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/native-ja-verified/ime-composing.png) · [取消し後](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/native-ja-verified/ime-cancelled.ax)

## サーフェス障害と復旧

`PRODUCER_CONNECTION_PROPERTIES_SURFACE_FAILURE` と `PRODUCER_CHORDMAP_PROPERTIES_SURFACE_FAILURE` の `initial` は初回失敗をAppKitの状態表示へ渡し、`resize` は2×から1×へ移るときに直前フレームを保持した。復旧後のConnection Propertiesの1×と2×は通常時と全画素一致した。Chordmap Propertiesの初回復旧後の本文も通常時と全画素一致した。倍率往復後はAXの値と矩形が一致し、本文210,000画素中99にRGB差があった。[接続の復旧比較](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/connection-recovery-pixels.txt) · [Chordmapの初回復旧後の診断PNG](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/native-map-initial/diagnostic.png) · [Chordmapの初回復旧比較](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/map-initial-recovery-pixels.txt) · [Chordmapの倍率往復後の比較](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/map-resize-recovery-pixels.txt)

どちらの面も復旧後に編集・Undo／Redo・保存と別起動まで操作し、保存CDPは通常時と全バイト一致した。Chordmapの倍率往復後は名前をTabで確定し、Fixedへフォーカスが移ることも確認した。[倍率変更時のログ](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/native-map-resize-verified/runtime.log) · [名前欄のTab](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/native-map-resize-verified/tab-from-map-name.focused)

## 接続の切替、再生成と再演奏

先行する接続先変更試験で用意した `Path Study.pro` と `EditMap.cdp` の作業コピーを使用した。`1BM Connection 1` のWeightを37から38に変更し、Propertiesを開いたまま `2EM Connection 1` へ移ると50を表示した。2接続の間を往復して両方の値を確認した。独立RIFF検査で、CDPの変更が対象接続のWeightのみに限られることを確認した。保存CDPのSHA-256は `382c6ff4710fd68cfe84180ddeb961a2a29359d26f45823213bd331140f5f9fe`。[先行の接続素材](macos-reskia-chordmap-integration-2026-11-29.md#変更した接続からの生成と別起動) · [接続切替と生成の手順](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/generation.py) · [切替先のAX](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/generation-native-verified/other-connection.ax)

`PathProbe.sgp` のCompose Chordsで3,072、6,144、9,216、12,288 tickに順にC、B、E、Cを生成した。保存SGPは先行と全バイト一致した。別プロセスの48 kHzのCore Audio callbackではDLSが288,000フレーム発音し、12秒で自然停止した。残響後のコールバックのピーク、期限超過、外部コールバック欠落、ルーティング欠落は0だった。0〜18,432 tickの48 kHzステレオ16-bit WAVは576,000フレームで先行と全バイト一致し、SHA-256は `76e9c7864dae53058b391edc8d692e9aa80a9ce322539976187b3c07524f055f`。音響録音・聴取と倍率の異なる物理ディスプレイ間の移動は統合試験へ引き継ぐ。[独立検査と再演奏](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/generation-verification.json) · [Core Audioの記録](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/playback-native/performed.json) · [範囲WAVの照合](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/range-audio.log)

署名済み候補、操作と画面の記録、保存CDP、生成SGP、範囲WAVをCT2000X8へ保管した。コピー先の署名と、検証資料1,408ファイル、候補132ファイルのSHA-256を照合した。[保管台帳](../../local/external-storage/juce-retirement-chord-connection-2026-12-02.tsv)

## 次の比較基準

同じ候補で `Start Length Proof.pro` を開き、Treeの `Segment1.sgp` と論理ノード `Segment1` を展開した。内蔵のAudioPathを選び、F11で「Audiopath」の名前 `Start Proof Embedded` を1×／2×、「Info」のGUID `{9BAE9542-BF7A-42C9-88F1-D487038C7DEB}` を2×で採取した。タブ切替後もProjectと両SGPは入力と全バイト一致した。[1×の名前](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/baseline-reference/audio-path-1x.png) · [2×のInfo](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/baseline-reference/info.ax) · [操作手順](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/survey.py)
