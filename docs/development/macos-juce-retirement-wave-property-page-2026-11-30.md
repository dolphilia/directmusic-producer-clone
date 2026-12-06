# Wave ToolsのWave property page

2026-11-30（日本時間）。段階2・1b。Wave ToolsのSample / LoopとPCM Editを切り替える欄を、固定版Reskiaの `ClassicComboPaint` と `ClassicChoicePopup` に移した。22 ptの候補行を使い、選択中の行を閉じた欄の上端に重ねる。AppKit親窓内に一覧を表示し、親がJUCEピアを直接使う場合は独立したAppKitパネルへ提示する。既存の `WaveEditor` が選択範囲・音量・ループ編集の操作と文書の履歴を受け持つ。[Wave Toolsの実装](../../apps/desktop/src/editors/WaveEditor.cpp)

## 候補と素材

| 対象 | SHA-256 |
| --- | --- |
| 旧候補の展開済みarm64実行ファイル | `2bf38c8458a5cc511b4d096cba4af50cb9195115112b0774827466d45d82cabf` |
| 新候補の展開済みarm64実行ファイル | `ea64fdcbd1a5b61eaedfc375cb06f5e464d706ae3324ad721990725dff128603` |
| 新候補のアドホック署名済みZIP | `16e23760479c74f4b8784f68afb829a8eabcf4079306f932534489011894e353` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| 入力の `Stereo.wvp` | `f0d2b345ce494f446f9d43657b4a0b6e48a51398aaacbb9967924fc7b01a2e68` |

ZIPを空の場所に展開し、arm64と `codesign --verify --deep --strict` を確認した。標準Releaseの全160件と、Reskia無効の比較構成の全159件のCTestに合格した。48 kHz・16-bitステレオの `Stereo.wvp` から候補ごとに独立した作業コピーを用意した。`--open`、`--ui-settings`、`--monitor-probe` で起動し、通常の画面比較では `PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を1にした。画面試験では音声機器列挙を省く診断用dylibを使った。[候補・署名・ビルド記録](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/wave-property-page-native/>)

## 入力・編集・保存

1. `Stereo.wvp` を開き、波形を右クリックして `Wave Tools...` を選ぶ。Sample / Loopの一覧を開き、Escで表示と欄のフォーカスが戻ることを確認した。Returnで一覧を開き直してPCM Editを選んだ。
2. PCM範囲を開始2048・終端32064（排他）にした。PCM volume (%)に87を入力してEscを押すと、範囲を保持したまま100に戻り、作業コピーのハッシュは入力と一致した。
3. PCM volume (%)を75にしてReturnで確定した。音量欄を出て文書を保存し、Undoで入力と同じWVPに戻ること、Redo後の保存が75%の保存結果と一致することを確認した。範囲を保持した状態で `Trim to Range` を実行し、30,016 framesに切り詰めた。保存後に別プロセスで開き直し、PCM Editで0〜30,016の範囲を確認した。

英語1280 pt・2×の保存WVPは旧・新で全バイト一致した。75%適用後は `d6e059e77b5d23618d1a0ba9c47db0a802307567f5f306cc2c1aafe7fd4338a2`、切り詰め後は `08f41d7001855aa15c867139516ed4cae54e80a352808b1cc29071d22f0b5a3b`。独立RIFF検査で前者は既存動作どおり全48,000 framesの左右PCMを整数の0方向への丸めで75%にし、後者はそのPCMの2048〜32064を保持することを照合した。ループは開始1000・長さ4000から、範囲と交差する部分の開始0・長さ2952に補正された。[旧の操作と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-page-old-en2/>) · [新の操作と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-page-new-en2/>) · [独立RIFF検査](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-page-riff.jsonl>)

## 配置と診断PNG

英語1280 pt・2×で欄は `236,138,200,24` pt。Sample / Loopを選択中の一覧は `236,136,200,48` pt、PCM Editを選択中は `236,114,200,48` ptで旧・新が一致した。各候補のクリック領域は幅200 pt、高さ22 pt。選択行が閉じた欄と重なり、一覧は文書の背後の操作部品より上に出た。文字幅は閉じたSample / Loopが88.5 pt、一覧のPCM Editが42 ptで一致した。画素差は閉じた欄19,200画素中1,116画素、Sample / Loop選択中の一覧38,400画素中1,294画素、PCM Edit選択中の一覧1,292画素だった。[配置と画素の比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-page-compare-en2.txt>)

`--snapshot-wave-property-page` は実際に開いた一覧の専用面をPNGに出す。同じ状態の実機撮影と比較すると38,400画素中132画素で最大1のRGB差だった。通常時は `Classic combo menu: dedicated Reskia NSView in owner AppKit window` を記録した。標準構成のWave property pageはReskiaの欄と一覧を使う。波形の右クリックでWave Toolsを開く親メニューと、Sample / LoopやPCM Editの既存入力部品は後続の台帳で追う。[一覧の診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-page-new-en2/diagnostic.png>)

日本語900 pt・1×で旧・新を、同じ900 pt・2×で新候補を試験した。1×の一覧は9,600画素中584画素で主に文字の輪郭が異なった。PCM範囲と音量の編集、取消し、Undo／Redoと別起動を照合し、各試行の保存値は英語1280 ptと一致した。この欄は候補選択を扱い、文字入力はPCM Editの既存欄で比較した。[日本語1×の旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-page-old-ja1/>) · [日本語1×の新候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-page-new-ja1/>) · [日本語2×の新候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-page-new-ja2/>)

## サーフェス失敗と復旧

英語1280 pt・1×で `PRODUCER_APPKIT_WINDOWS` を設定せず、`PRODUCER_COMBO_SURFACE_FAILURE=initial` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE=initial` で初回作成失敗を起こした。独立AppKitパネルが `Choices unavailable` を表示し、Reskiaによる一覧の復旧とAXの候補行を確認した。復旧後の編集と別起動の保存値は通常試験と一致した。[初回の状態表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-page-new-initial/first-initial-01.png>) · [復旧後の操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-page-new-initial/>)

同じ環境変数を `resize` にして一覧を開いたまま同一画面で2×→1×→2×へ切り替えた。欄と一覧の作成失敗時に前のReskiaフレームを保持した。2×復帰後は切替前と38,400画素が一致し、Esc後のフォーカス復帰と、選択・切り詰め・保存・別起動を照合した。倍率の異なる物理ディスプレイ間での移動は統合試験に引き継ぐ。[倍率往復と復旧](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-page-new-resize/>) · [復帰後の画素比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-page-compare-resize.txt>)

## 固定範囲WAVと実機Core Audio

音量75%の保存物の作業コピーを開き、PCM Editで2048〜32064を選んで `Export PCM...` からOSの保存パネルに進んだ。旧・新とも48 kHz・16-bitステレオ・30,016 framesのWAVを出力し、SHA-256は `288c66bf625c97eb3d26ae52c99bf2f5d4fdff594726c1c9fcb5d70865a2efb0`。実際の出力名は両候補とも `Stereoframes-2048-32064.wav` だったため、そのファイルを独立RIFF検査に使った。左右のPCMは切り詰め済みWVPと一致し、書き出し前後の作業WVPのハッシュも一致した。[旧の書き出し](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-page-export-old-final/>) · [新の書き出し](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-page-export-new-final/>) · [WAVの独立RIFF検査](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-page-export-riff.jsonl>)

診断用dylibを外し、MacBook Pro内蔵スピーカーの48 kHz Core Audioで元のWVPと切り詰め済みWVPの試聴・停止・再試聴を実行した。`--wave-audition-probe` の4試行でWave framesと停止後の無音を確認した。旧・新のピークは入力0.157770、編集後0.118761で一致した。編集後のWave framesは旧・新とも57,758。callbackは254〜255回だった。音響録音・聴取は統合試験に引き継ぐ。[Core Audio試聴のJSON](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-page-audio/report.json>)

## 次のWave Track Properties

同じ候補の英語1280 pt・2×で `Layer Study.pro` を開き、Treeで `Layer Host.sgp` → Layer Host → Wave Track 2をたどり、右クリックからPropertiesを表示した。Wave PartのPlay order欄は `716,558,111,20` ptで `in order from first`、Lock ID欄は `885,558,91,20` ptで `<None>`。Track Group AssignmentのTrack Group欄は `726,460,59,19` ptで1だった。15 ptの一覧を開いてEscでそれぞれの欄に戻り、入力を保持した。入力と取消し後のハッシュは一致した。次はTrack Groupを2に変え、Undo／Redo、保存・別起動まで旧候補で確認する。[3欄の旧一覧・操作と入力SHA-256](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-track-options-baseline/>)
