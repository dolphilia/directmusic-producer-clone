# Sequenceの縦スクロールバーを操作部の描画層へ移動

2026-12-05。横TimelineのSequenceトラックで、ピッチ用スクロールバーの矢印やつまみがTimelineに覆われ、灰色の帯になる回帰を修正した。修正前の独立方式では初期表示から、共有方式では矢印でスクロールした後に再現した。どちらもクリックに応じてAX値は変化していた。[修正前の画素とAX値](../../local/juce-retirement-dec01/appkit-native-sequence-scrollbar-layer-proof.9wrrvq/reference-pixels.txt)

ToolGraphのスクロールバーを移した候補 `8694f3c2…` で、英語2×の共有・独立を再試験した。Sequenceのピッチは矢印で57→58→57、つまみで57→87.495。隣接するMuteは0→1→0だった。両方式の初期・移動後・復元後の画面で、矢印とつまみが表示されることと入力Projectの全バイト保持を確認した。[共有・独立の再試験](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-05/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-toolgraph-assignment-scrollbars-accepted.AS1M7g/live/sequence/>)

スクロールバーのReskia面をAppKitの操作部と同じ層へ置いた。共有方式では主窓のAppKit面、独立方式では子文書のAppKitホストを使い、いずれも文書本体より手前に描画する。クリップは従来どおり文書と表示領域から求める。[NativeScrollbar](../../apps/desktop/src/appearance/NativeScrollbar.cpp) · [描画層の選択](../../apps/desktop/src/appearance/NativeEditorCanvas.h) · [AppKitへの配置](../../apps/desktop/src/sequence/SequenceView_mac.mm)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `b978ed168e23f3eaa8af6fb0dccb4349e333e66b1d493dbccb43a54f47e6e6e0` |
| 署名済みZIP | `6d935b858c34e13134a0c1e774e792675b32eed1511dc4bf7f5a91f666e3d2ad` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

`Windows Focus Baseline.pro` の作業コピーで、英語2×と日本語900 pt・1×を共有・独立の両方式で照合した。初期、下向き矢印での移動後、上向き矢印での復元後を比較し、4試行の計12画像で両端の矢印とつまみを確認した。AX値は4試行とも57→58→57。英語の両方式で、つまみのドラッグにより57→87.495となった。英語ではMuteの縦スクロールバーも0→1→0で復元し、画面に表示し続けた。すべての試行で作業Projectのファイルは全バイト一致した。[修正後の画面](../../local/juce-retirement-dec01/appkit-native-sequence-scrollbar-layer-proof.9wrrvq/sequence-track-corrected.png) · [画素の照合](../../local/juce-retirement-dec01/appkit-native-sequence-scrollbar-layer-proof.9wrrvq/candidate-pixels.txt) · [独立方式のドラッグ](../../local/juce-retirement-dec01/appkit-native-sequence-scrollbar-layer-proof.9wrrvq/fixed-independent-en2/workspace-rails.json) · [共有方式のドラッグ](../../local/juce-retirement-dec01/appkit-native-sequence-scrollbar-layer-proof.9wrrvq/fixed-shared-en2/workspace-rails.json)

標準ReleaseのCTest全160件と比較構成の全159件が通過した。再リンクした実行コードは展開候補と一致した。描画専用140オブジェクトのJUCEヘッダー参照と、アプリ側73オブジェクトの描画・組版・画像への直接参照は各0件だった。[候補、CTest、監査](../../local/juce-retirement-dec01/appkit-native-sequence-scrollbar-overlay-signed.tnjxKS/)

候補267件と検証資料371件のハッシュ、展開バンドルの署名をCT2000X8の保管先で照合した。[保管台帳](../../local/external-storage/juce-retirement-native-sequence-scrollbar-overlay-2026-12-05.tsv)

## 2026-12-06の再試験

AudioPathの文書peerを外した署名済み候補 `112a8f62…` でも、共有・独立の英語2×でSequenceの縦スクロールが57→58→57、Muteが0→1→0となり、つまみのドラッグも通過した。両レーンの各矢印を開始前・移動後・復帰後の画像で確認し、作業Projectの全バイト一致を確認した。[共有方式](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-direct-audiopath-accepted.bHDk7Z/live/sequence/shared-verified-en2/>) · [独立方式](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-direct-audiopath-accepted.bHDk7Z/live/sequence/independent-verified-en2/>) · [画素の照合](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-direct-audiopath-accepted.bHDk7Z/live/sequence/rail-pixels-verified.txt>)

2026-12-06の再確認では、DLS Wave Poolの横バーを移した候補 `4e556fcb…` でも、SequenceとMuteの上・下矢印は比較したすべての状態で各64画素の濃色部分を持ち、短いクリックでSequenceは57→58→57、Muteは0→1→0と移動した。共有方式を含め、操作後のProjectは入力と全バイト一致した。先行の独立試行ではSequenceの戻りが56になったため、ボタンを離すまでの時間を計測し、実測65 ms未満の単発操作を再試験した。[矢印の画素と位置](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-wave-controls-accepted.Qedqls/live/sequence/rail-pixels-short.txt>) · [独立方式の操作](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/scratch/internal-checkout/local/juce-retirement-dec01/appkit-native-dls-wave-controls-accepted.Qedqls/live/sequence/independent-short-en2/>)

同日のPattern Roll入力候補 `d057e13e…` で、英語2×の独立・共有方式を再試験した。両方式でSequenceは57→58→57、Muteは0→1→0、つまみのドラッグを確認した。開始前・移動後・復元後の両端の矢印は各64画素の濃色部分を表示し、作業Projectは全バイト一致した。[画素の照合](../../local/juce-retirement-dec01/appkit-native-pattern-roll-context-proof.3ZkkNI/sequence/rail-pixels.log) · [独立方式](../../local/juce-retirement-dec01/appkit-native-pattern-roll-context-proof.3ZkkNI/sequence/independent-en2/workspace-rails.json) · [共有方式](../../local/juce-retirement-dec01/appkit-native-pattern-roll-context-proof.3ZkkNI/sequence/shared-en2/workspace-rails.json)

Timelineの親バーをAppKitへ移した候補 `d9b4003e…` で、英語2×の独立・共有方式を再試験した。Sequenceは57→58→57、つまみのドラッグで57→87.495、Muteは0→1→0。開始・移動・復元の各画像で上下の矢印が各64画素の濃色部分を表示し、Projectファイルは全バイト一致した。[独立方式](../../local/juce-retirement-dec01/appkit-native-timeline-document-rails-proof.7bwYur/keyboard-tracks-en2/) · [共有方式](../../local/juce-retirement-dec01/appkit-native-timeline-document-rails-proof.7bwYur/keyboard-tracks-shared-en2/) · [矢印の画素](../../local/juce-retirement-dec01/appkit-native-timeline-document-rails-proof.7bwYur/keyboard-rail-pixels.log)
