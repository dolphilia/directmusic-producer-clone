# 横Timelineの展開したWaveレイヤー

2026-11-30、macOS arm64 Release。展開候補の実行ファイルSHA-256は `28992e6f1345a33680fc8b1c57df7de282965a6be7e2c1f8e7660c790ebf22b6`、ZIPは `edc1649298677d63dc6cac70cdeff345a67294169308b350937a1b40f569c5d5`。固定ReskiaのSHA-256は `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。署名を検証し、ReleaseのCTest 160件が成功した。先行候補の実行ファイルは `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。[先行候補と環境](macos-juce-retirement-baseline-2026-11-30.md)

独立した作業コピーを1280 pt・2×で開き、 `PRODUCER_APPKIT_WINDOWS`、 `PRODUCER_RESKIA_CONTROLS`、 `PRODUCER_RESKIA_EDITORS`、 `PRODUCER_APPKIT_RESKIA_FRAME` を1にした。試作は `PRODUCER_NATIVE_WAVE_ROW=1`。展開後のWaveレイヤーの波形、拍線と罫線、選択・配置プレビューを専用NSViewに描く。Waveの範囲計算・サムネイルと編集コマンドをホストから共有する。Variation部品・共通見出しと折りたたんだレイヤーには既存経路が残る。

| 素材と時刻方式 | Project SHA-256 | Segment SHA-256 | UI設定 SHA-256 |
|---|---|---|---|
| 日本語 `Layer Study.pro`／`Layer Host.sgp`、Clock Time | `1376b92ed981b76329d191304ab1c3c6761573f7546da15fcf617497d826e567` | `0b8a28bbb10f068f291474a7e3b2ac7e7fef917436058450aa05e982136cbbbf` | `d23c5c6ac41131009a638faf704d7d205526072e251a44a546c7750945b59d3d` |
| 英語 `Case.pro`／`SfxAlarm.sgp`、Clock Time | `8c6a27cef1f122f5672b442a81f74af5d1eca099155666d4676ee1b5bcaf583f` | `df142a256145a7e98e9e8d3b6d1608bcabbb0f07cbcb1a5e8c7cd01ba9b1562b` | `a2bd2538cf35ba8fc63b159d4acba7eccd7f23f86c444014b5a9e8c4af5f8a15` |
| 英語 `Vertical Integration.pro`／`00 Integrated Segment.sgp`、Music Time | `44fbbd02c3e0c9da78a108816b5e84401a44c4c09a8278740fea28904383e07b` | `53026e01d96981ea223283761fb2f72033f8b8a7c2fe2b176eee131f768ec015` | `81e0b989f5d89242119ed6edd834add6d1c5179e2e20381b60d2f7cbdb010ebe` |

Wave素材のSHA-256は `Chime.wvp` が `2116f04765f0a15d863e75504d0b00dd7b783b98eaebddd997ce98adb5d1a7db`、 `Pulse.wvp` が `3ddc4e7df0bb196ef36484d127dad6ebca770734845f00b4ca3ecf9500af6750`、 `SfxAlarm.wvp` が `2ce761c2898831ae0ec26c5d0b314fe18147c04e9342cfaf7d11e0b4317498cf`、 `Click.wvp` が `ead22d7e67892132cb0468ff9213bf90ad847c4d100bf4fc3fa37f0a819242a5`。Wave Trackの `trkx` にある時刻方式フラグを解析して区別した。

## 通常操作、画像と保存

- Layer HostでWave Part 1を開き、レイヤーbのChimeを選択した。F11からEndをロックしてスピンの無効化を確認した。解除後、再生設定のスライダーをドラッグして0→−6.15 dBをApply Placementで確定した。Undoで入力と全バイト一致し、Redoと別起動で−6.15 dBに戻った。 `waih` の減衰以外は同一で、保存SGPは `65a3e87630c2782cc57fb68c3a6ef8075ca529da1b5c5dac0f612f832625bb16`。展開画像のWave本体では220,800画素中581に差があり、レイヤー罫線の1,380画素は差0だった。
- SfxAlarmで波形を選択し、F11のStart Msを0→100とした。Undo／Redo・保存・別起動と、同じ点から同じWave Propertiesを開けることを確認した。両候補で `waih` の物理開始だけが0→1,000,000（100 ns単位）になり、長さ14,632,699とoffset 0を保持した。既存の配置更新で `segh` の2,248 tickと基準長フラグが更新され、2,402 tick・基準長なしになった。保存SGPは `1d30fd8d28ae2a74bdbadaeca3c7f4a5659728af63be8095c6bcbf479ac7b02e`。波形内18,810画素と罫線360画素は差0、ラベルを含む29,700画素中506に差があった。
- 00 Integrated Segmentを横表示で開き、Part 1・Layer aのClickを24 pt右へドラッグした。Esc後に保存して入力と全バイト一致し、解放した試行で物理・論理時刻が2,304→3,072 tickになった。長さ768 tick、レイヤー、offsetを保持した。Undo後のバイト一致、Redo、別起動でBar 2・Beat 1・Grid 1・Tick 0を確認した。保存SGPは `2dbb62e62431047452119734672865bca64d3758e9f188e0a5be52f59011079f`。試作と先行の両方で比較領域129,200画素中の差345はラベル領域にあり、波形の3,200画素に差はなかった。

## 音声と再試験

48 kHz・16-bitステレオの範囲書き出しは両候補で試行ごとに全バイト一致した。Layer Hostの0〜6,144 tickは各192,000フレームで、入力 `981ea6133e467d9db633bba6744a3767e27a4dd0f6760919e33ee33290ed231f`、編集後 `803956797c2a1f0ac8940bed1f6c0d6158b6adf3f4af974044ff45c47b96bd5c`。SfxAlarmの0〜2,248 tickは入力70,237フレーム `2a235dc21d08c6f10566a94086ef324b41f9e57c4fd53730ddb1723dc712983c`、編集後70,250フレーム `715d27e5a53fb6a3e57b578c702a2e0d811619907857eb9101d8c451439a8627`。00 Integrated Segmentの0〜6,144 tickは各192,000フレームで、入力 `22c0d342b2be333a832ddf754e29a1789d356272365cf4dced3ed71b8669bca5`、編集後 `c11edca1f4381a7875e852a32875bf0aa51368c13b34d093add205e36fc88afb`。応答しないCore Audioデーモンの影響を避けるため、診断用ライブラリで両候補とも音声デバイスを外した。[診断条件](macos-juce-retirement-warnings-2026-11-30.md#単一ボタンの提示の追試)

証拠は外部ディスクの `scratch/juce-retirement.ve8TlH/wave-row-tests/`。 `wave-*`、 `echo-*`、 `music-*` の `edit` と `reopened` に通常画像、AX、ログ、保存ファイルがあり、 `verify.json` と `pixels.json` が比較結果。専用PNGはLayer Host `be3020f46e3634e419b60205fc9870e62f7c269fe15659fda0a349b3f9433c7c`、SfxAlarm `3dce05b45c76186b10623044949f4479de7d1d352bdd355d871dede3222cc1f6`、別起動したMusic Time `1157d6a6cee7de4639bf924fd6ea216a2e3b6ca8d160538837897284f613d44c`。

Treeからのドロップ（禁止・Esc・配置）、重なり・欠落素材、Variationと折りたたみ、900 ptと1×、実機Core Audioを引き継ぐ。
