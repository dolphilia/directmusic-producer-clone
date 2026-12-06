# Loopの時計時刻の負数警告

2026-12-01（日本時間）。段階2。`ClockTimeWarning` の白い本文、記号、ボタン帯とOKを `ClassicWarningPaint` で専用NSViewへ描いた。DLSとSignpostの専用警告と描画処理を共用し、従来と同じ記号と背景を渡す。数値の検証と入力欄への復帰はLoopタブの既存処理、アクセシビリティと操作は既存ウィンドウが仲介する。比較構成は移行前の描画を保持した。[負数警告と入力](../../apps/desktop/src/editors/ProducerProperties.cpp) · [専用描画](../../apps/desktop/src/appearance/ClassicWarningPaint.cpp)

## 候補と素材

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `1ab709a1bfca0c806ea9cceca9c3602c48273898b84181caa7a86ae7d30df340` |
| アドホック署名済みZIP | `fd24ab46ffb427dcb1a79fe2b57258cede890c09f2d59712dbf88cd7e7679353` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| 入力 `Transport Proof.sgp` | `ed44bcbf652c67bbc70e2291262071edadd06b65e1ae4c1c5413a70a6908ef86` |
| 5000.5 msに訂正後のSGP | `20499b1c68355708e32cc131d37289ac781a338598a36ff4b500106103158210` |

先行候補は共通通知を移行した `5932b263…`。新候補はZIPから空の場所に展開し、arm64と `codesign --verify --deep --strict` を確認した。標準ReleaseはCTest全160件、比較構成は全159件が通過した。専用描画の依存記録はJUCEヘッダーを含まない。[候補と依存](../../local/juce-retirement-dec01/clock-warning-candidate/) · [標準CTest](../../local/juce-retirement-dec01/clock-warning-release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/clock-warning-compat-ctest.log)

## 負数からの復帰と保存

`Transport.pro` の作業コピーで `Transport Proof.sgp` の浮動Propertiesを開いた。LoopタブのClock Time Endへ `-1` を貼り付けてReturnを押すと、221×122 ptのクライアント領域に警告が出た。英語2×でOKの押下と解放、日本語2×ではReturnで閉じた。先行候補とAXの本文・OK・タイトルの矩形は一致し、本文の字形上端は英語2×で2画素上に移った。両言語でClock Time Endにフォーカスが戻り、Escで5000 msに復元した。復元時のSGPは入力と全バイト一致した。[先行](../../local/juce-retirement-dec01/length-loop-candidate-en-clock-warning-baseline-current/clock-warning/) · [英語](../../local/juce-retirement-dec01/length-loop-candidate-en-clock-warning-new/clock-warning/) · [日本語](../../local/juce-retirement-dec01/length-loop-candidate-ja-clock-warning-new/clock-warning/)

英語2×でClock Time Endに5000.5 msを入力して保存し、別起動で同じ値を復元した。両候補の保存SGPは全バイト一致した。独立したRIFF読取りで `segh` の開始は30,000,000、終端は50,000,000から50,005,000に変わったことを照合した。単位は100 ns。[保存値の照合](../../local/juce-retirement-dec01/length-loop-candidate-en-clock-warning-new/clock-warning/saved-verification.json) · [別起動](../../local/juce-retirement-dec01/length-loop-candidate-en-clock-warning-new/clock-warning-reopened/)

`--snapshot-clock-time-warning` のPNGと画面で、OS枠の境界を除く90,200画素のRGB差は最大1だった。`PRODUCER_CLOCK_TIME_WARNING_SURFACE_FAILURE=initial` でAppKitの状態表示から復旧し、Returnで警告を閉じ、数値入力へ戻った。[診断](../../local/juce-retirement-dec01/length-loop-candidate-en-clock-warning-new/clock-warning/diagnostic-comparison.json) · [初回失敗](../../local/juce-retirement-dec01/length-loop-candidate-en-clock-warning-initial/clock-warning/)

英語と日本語の1×でも負数、Return、フォーカス復帰とEsc後の5000 msを確認した。`resize` では警告を開いた状態で同じ画面を2×→1×→2×に切り替え、前フレームを保持した。回復後は境界を除く90,200画素が切替前と一致した。元の倍率へ戻した。倍率の異なる物理ディスプレイ間の移動は統合試験に引き継ぐ。[英語1×](../../local/juce-retirement-dec01/length-loop-candidate-en-clock-warning-1x/clock-warning/) · [日本語1×](../../local/juce-retirement-dec01/length-loop-candidate-ja-clock-warning-1x/clock-warning/) · [倍率変更](../../local/juce-retirement-dec01/length-loop-candidate-en-clock-warning-resize/clock-warning/) · [表示倍率](../../local/juce-retirement-dec01/clock-warning-scale.log)

共用描画を使うDLSとSignpostを再試験し、本文とOKのAX矩形、Returnで閉じた後のProject TreeとCompose Chordsへのフォーカス復帰を確認した。[DLSの回帰](../../local/juce-retirement-dec01/clock-warning-dls-regression-return-en/) · [Signpostの回帰](../../local/juce-retirement-dec01/clock-warning-signpost-regression-en/)
