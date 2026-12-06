# Output StatusのAppKit操作と浮動窓

2026-12-04。JUCE描画退役の段階6b。標準構成のOutput Statusを、Reskiaで描画するメーター列とAppKitボタン、AppKitの共用横スクロールに移した。同じ操作部をドックと浮動窓で使い、浮動窓の埋め込みJUCE peerを外した。チャンネルの観測とミュート・ソロは既存のAudioPlayerへ渡す。PChannelの改名はAppKitの入力を使い、完了・取消し後に対象ボタンへフォーカスを戻す。[操作部の実装](../../apps/desktop/src/appearance/NativeOutputStatusControls_mac.mm) · [音声モデルとの接続](../../apps/desktop/src/appearance/OutputStatusToolbar.cpp)

| 展開候補 | 実行ファイルのSHA-256 | 確認内容 |
| --- | --- | --- |
| `appkit-native-output-status-palette-signed.lTBOBu` | `f08a108c858a29174b0bf2e050bd6e53abef98a3643eb85983cefe18a5bd44a3` | 日英のメーター操作・改名と32チャンネル |
| `appkit-native-transport-options-selection-signed.fXB9in` | `e9cd310cafc705a81cb5e96ea4694370940e40ea8d15257e777da70d50e14d17` | 先行候補との実アプリのキー比較とAppKitキー試験 |

両候補で標準ReleaseのCTest全160件、比較構成の全159件が通過した。ZIPから展開したarm64アプリの署名を検証した。[操作用候補](../../local/juce-retirement-dec01/appkit-native-output-status-palette-signed.lTBOBu/) · [キー試験用候補](../../local/juce-retirement-dec01/appkit-native-transport-options-selection-signed.fXB9in/)

## メーター、改名、スクロール

`Meter Study.pro` の作業コピーを英語2×・日本語1×で開いた。PChannel 5と10が同時に発音し、単クリックとダブルクリックからミュート、解除、ソロと停止を確認した。実機Core Audioは48 kHzで、停止後の最終ピークとモニター欠落は双方0。観測したDLSフレーム数は英語495,104、日本語490,496だった。32チャンネルのケースでは右端827 ptに移動し、PChannel 32のミュートと解除を行って左端0 ptへ戻った。[メーターと32チャンネル](../../local/juce-retirement-dec01/appkit-native-output-status-palette-proof.CEVWWI/output/)

英語と日本語で改名の表示、Returnの確定、Escの取消し、フォーカスの復帰と別起動を照合した。日本語はKotoeriでの変換を試した。同じ候補でSynth Statusの浮動窓も再試験した。[改名](../../local/juce-retirement-dec01/appkit-native-output-status-palette-proof.CEVWWI/rename/) · [Synthの回帰](../../local/juce-retirement-dec01/appkit-native-output-status-palette-proof.CEVWWI/synth/)

## キー配送の確認範囲

署名済み候補と同じネイティブ操作部を使う検証用AppKitプログラムで、浮動とドックの両方のボタンをファーストレスポンダにし、AppKitのイベントキューへOption＋Spaceを投入した。双方でソロだけが動作し、浮動で通常Spaceはミュート、F2は改名を1回ずつ呼び出した。[AppKitイベント試験](../../local/juce-retirement-dec01/appkit-output-key-routing-proof.5GL4jN/)

実アプリでは、通常SpaceとOption＋Returnを合成入力し、標準のAppKitドック・浮動と先行の浮動窓で同じ効果を観測した。Option＋Spaceの同じ合成入力は3ケースとも状態を変えなかった。実アプリでの物理Option＋Spaceは統合試験に引き継ぐ。署名済み候補と証拠をCT2000X8へ保管し、コピーのハッシュと署名を照合した。[先行と標準の入力比較](../../local/juce-retirement-dec01/appkit-output-key-comparison-proof.b29Ev1/) · [外部保管台帳](../../local/external-storage/juce-retirement-native-output-status-2026-12-04.tsv)
