# C版プロトタイプのClay移行

2026-11-28（日本時間）。C17のGUIでProject Tree、Splitter、文書領域、Properties、ステータスバー、ツールバー各行の矩形をClayから取得するようにした。描画と入力判定は同じ論理ptの矩形を参照する。ツールバーの行送りはReskiaで測ったボタン幅と既存の余白・間隔からCで計算する。Splitterの幅制限、タブ、TimelineとScriptの編集座標はCとAppKitで処理する。 [実装](../../apps/c-prototype/layout.c) · [GUIからの利用](../../apps/c-prototype/main.c)

## 候補と比較基準

ソースは `7e7398388010b8e2ad2c401a979ff95885bc93a2` と記録した作業差分。macOS arm64の `macos-release` を新規構成し、`cmake --build … --target producer_c_prototype` でCPU専用とANGLE統合をビルドした。ZIPから別展開し、arm64、署名、Clayライセンスの同梱を確認した。Yogaの取得、ヘッダー、リンクをC版GUIから取り除いた。 [作業差分](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/clay-layout/source.patch) · [構成と展開コマンド](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/clay-layout/build-release.sh) · [固定依存と差分のSHA-256](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/clay-layout/source-and-dependencies.sha256)

| 展開候補 | 実行ファイルのSHA-256 |
| --- | --- |
| `clay-layout/cpu/expanded` | `a9b2db1f7a31382ab2b80df17915993bfd95d322d7cea26fe348d540a44288a1` |
| `clay-layout/angle/expanded` | `f2a0143161bd264e632d199a0808c1dc69edd08f7e75badf9329918018634f51` |

Clayはv0.14の `b25a31c1a152915cd7dd6796e6592273e5a10aac` に固定した。GLFW `a74efa0d`、JUCE 9.0.5 `d60b7a78`、Reskia `b7e15639` とSkia `92b1f4ed`、ANGLEヘッダー `c5bf49e7` とランタイム `29fc8ab83da9` を使用した。CPU専用候補のReskiaはGanesh GLES無効のReleaseを使用した。 [依存とライセンス](../../THIRD_PARTY_NOTICES.md#clay) · [ReskiaとANGLEの採取元と構成](c-prototype-angle-2026-11-28.md#固定依存と展開候補) · [CPU専用バンドル](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/clay-layout/cpu/bundle.sha256) · [ANGLE統合バンドル](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/clay-layout/angle/bundle.sha256)

表示比較にはYoga版の `relocated-13`、矩形とコールバックの比較には `7e739838` の変更前のYogaコードを使った。 `EditPosition` と `Script Audition Proof` は比較対象ごとに元の相対配置を保って複製した。保存SGPの比較元は現行C++ arm64 Release `ffebe547`、実行ファイルSHA-256 `d3d5d4804658ffcaa8a39cd2136d725895839743e3df17577f45b324059da0ca` のGUIで作成した。 [Yoga版のソースと展開証拠](c-prototype-clean-release-2026-11-28.md) · [現行C++のEditPosition比較](c-prototype-angle-2026-11-28.md#描画とgui) · [EditPosition入力](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/clay-layout/edit-position-inputs.sha256) · [Script入力](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/clay-layout/script-inputs.sha256)

## 直接影響する検証

- **配置。** 600〜1280 ptの全整数幅、400・640・875 ptの高さ、Tree幅7条件で同じReskiaの測定値を渡した。14,301条件の214,515個の矩形がYoga版と完全に一致した。行送りが変わる607・713・809 ptとその直前、Splitterの端数および最大幅を含む。 [比較コマンド](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/clay-layout/run-geometry.sh) · [結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/clay-layout/geometry.log)
- **GLFWウィンドウ。** 比較版と明示GPU候補を `--gpu --frame-log`、CPU専用候補を `--cpu --wide --frame-log` で開いた。比較版とGPU候補の900 ptを目視し、GPU候補で900→600→1280 ptに変更した。CPU専用候補では1280→600→808→809 ptで行送りを確認した。いずれもRetina 2倍で、640 ptの高さに対し高さ1280 pxのフレームを生成した。ANGLEの実レンダラーはApple M1 ProのMetalだった。ANGLEライブラリに存在しないパスを渡すと、900 ptでCPUのフレームを生成した。Reskiaのpbufferの結果は採用版の既存記録を使用した。 [CPUのフレーム](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/clay-layout/cpu/frames.txt) · [ProducerのANGLEウィンドウ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/clay-layout/angle/frames.txt) · [CPUへの切替](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/clay-layout/angle/fallback.log) · [Reskiaのpbuffer試験](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/reskia-angle-pbuffer-pinned.log)
- **入力位置と保存。** 画面操作ツールではネイティブの窓枠をリサイズできた。GLFWのクリック時のカーソル位置を再現するため、元のマウス・スクロールのコールバックに試験座標を渡した。600 ptで2行目のInstrumentsの開閉を確認した。900 ptでSplitterを311 ptに移し、TreeでMixedRulersを開き、タブでEditPositionへ戻った。横に72 tickスクロールし、ノートを192→384 tickへ移動してツールバーで保存した。Yoga・Clayの両試験と現行C++版のSGPは全バイト一致し、SHA-256は `8bc20cbb08b312af7e69f8bedaf36df2fca685c99930896ea9afd117ea89543b`。 [入力試験](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/clay-layout/run-interaction.sh) · [結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/clay-layout/interaction-clay.log)
- **IMEの候補位置。** 同じ試験から実際のAppKitの `NSTextInputClient` を呼び、未確定の「にほんご」の候補矩形を照合した。結果はYogaと一致した。Propertiesの名前欄では900→1280 ptで候補位置が右へ380 pt、Scriptでは900→600 ptの行送りで候補位置が下へ32 pt移った。両方で取消しを確認した。今回の確認範囲はAppKitが返す候補矩形と未確定入力の取消し。OSの日本語候補パネルを操作した記録は `relocated-13` を参照する。 [入力試験のソース](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/clay-layout/interaction.m) · [既存の実機IMEの記録](c-prototype-clean-release-2026-11-28.md#ウィンドウ文書日本語ime)

第2節のClay移行を通過した。全件のCTestと共通のGUI・IME・音声回帰は統合監査で行う。次はDirectMusic Sequenceの `evtl`／`curl` の読み取りをC17へ移す。 [次の作業と監査条件](../plans/c-prototype-implementation-plan.md#7-機材を待たずに進めるc移植)
