# 横TimelineのGrooves行を直接描画

2026-11-30。英語1280 pt・Retina 2×。先行展開候補 `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c` と試作のarm64実行ファイル `70bfbc728ecbe1fad5f3f97443b8ff24a9de4dcae3f2a9495651972f5f92f407` を照合した。試作はアドホック署名済みZIP `51222412c2f2379a1d3d4ac89c3ac9fc6ff9810727fbd03e18f401d2ec3eb329` から空の場所へ展開し、署名検証後に起動した。両候補でAppKit窓、Reskiaの外枠・部品・エディターを有効にし、試作では `PRODUCER_NATIVE_SEQUENCE=1` と `PRODUCER_NATIVE_COMMAND_ROW=1` を加えた。同じMacの診断条件で音声デバイスを切り離した。[比較候補と固定版Reskia](macos-juce-retirement-baseline-2026-11-30.md) · [音声デバイスの診断条件](macos-juce-retirement-warnings-2026-11-30.md#単一ボタンの提示の追試)

各候補の作業コピーの入力は `Event Track Study.pro`（`e5eb03951d7a2baecbb377bc9dcd2d1ee485c5fa4e317af46b0dfb3ce02b7cd3`）、`Segment1.sgp`（`6be868fcc3c47b09cbd5cf2e9126fac141cd5e86db2bf8585f980259d6d44e72`）、UI設定（`a2bd2538cf35ba8fc63b159d4acba7eccd7f23f86c444014b5a9e8c4af5f8a15`）。プロジェクトの参照先を含むハッシュは各実行の `input.sha256` に保存した。[従来の操作と保存値](reconstruction-gui-groove-lyric-2026-11-12.md)

| 通常操作と状態 | 比較結果 |
| --- | --- |
| TreeからSegment1を開き、第2小節のGrooves行の `(428, 219)` ptを選びF11 | 既存の小節単位のクリック領域で、両候補とも `Fill (2-4) [Seq]` とGroove Level 3を表示。専用NSViewでは拍線、選択面と左右の白線、文字を描く。見出しとPropertiesは既存ホストが提示する。 |
| Increase Groove Level、保存、Undo、Redo、別起動して再選択 | 両候補でレベル4を復元。SGPは `53430f847257d8e45fa7f2cd4280cfb04a46ea6c9f90d4964b7a043e382145f8`。独立読み取りで `cmnd` の時刻3072、小節・拍の生値1・0、type 1、range 2、repeat 2を保持し、offset 1220のレベル1 byteだけが3→4へ変わった。Undoで入力と全バイト一致した。 |
| 水平ズーム8回とスクロールバーのドラッグ | 両候補の倍率2.235174、左端5396 tick、編集位置3584 tick。前の小節から引き継ぐGrooveを、次の小節頭に幅を測って表示する。 |
| 画面と専用PNG | 行の28,000画素で基準869、選択866、編集確定と別起動903画素のRGB差。下側罫線2,800画素と、文字より下の選択面490画素は一致した。横スクロール時は行の79,200画素中317画素に差があり、文字付近に収まった。専用PNGのSHA-256は `22959de23413b9bc98809164aef6d05565cf59ec6473e3433c332fe3422ce6f9`。 |

0〜11,520 tickのWAVは両候補の入力・変更後の4本とも48 kHz・ステレオ360,000フレーム、SHA-256 `01ccd743427bf7e2bf9cafe719ace6b4da13c8ee98889d132abd32839b152fb9`。この素材で両候補の通常再生を再開し、Groove変更を含むCore Audioの実機試験を行う。戻り先のない末尾、レベルのないEmbellishmentと継承注記が同居する場合、共用ビューを使う各行の再生中の位置線も再試験対象。

試作のReleaseで全160 CTest成功。証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/` の `native-command-row/` と `command-lane-tests/`。後者の `cues-*-final/{edit,reopened}/` に通常GUIと別起動、`cues-*-scroll/edit/` に左端5396 tickの画像と状態、`verified.json` に独立読み取り、`compared-pixels.json`・`scroll-pixels.json` に画素比較、`wav.json` にWAV照合がある。[直接描画の組版と選択](../../apps/desktop/src/sequence/SequenceScene.cpp) · [台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md#juce描画退役の依存追跡段階0)
