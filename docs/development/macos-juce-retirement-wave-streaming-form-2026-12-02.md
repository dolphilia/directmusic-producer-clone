# Wave Streaming

2026-12-02（日本時間）。段階2。Wave ToolsのSample / Loopから開くWave Streamingの本文、枠、ラベル、Apply／CancelをReskiaの専用ビューへ移した。PlaybackとPrerollは既存の `ClassicChoicePopup` を使い、Read-aheadはAppKitで編集する。共用の `TextChoiceContent` に画面とTab順に従って選択欄と文字入力欄を渡し、既存のモーダル窓が文書の変更を仲介する。先読み値の検証とWaveへの書込みは両構成で同じ処理を使う。[Wave文書との接続](../../apps/desktop/src/editors/WaveEditor.cpp) · [共用ビュー](../../apps/desktop/src/appearance/TextChoiceContent_mac.mm) · [一覧の先行受入](macos-juce-retirement-document-modal-choices-2026-11-30.md)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `c31c28ed0589c9d5e633c6e0e34e109b014dcd8cb7228b2414437443eaa7c8f4` |
| アドホック署名済みZIP | `a36d57ffe4cb0a29979682e10a3016f33f478e6df93a45c311f439968d78bc9e` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| 入力 `Stereo.wvp` | `f0d2b345ce494f446f9d43657b4a0b6e48a51398aaacbb9967924fc7b01a2e68` |
| 入力 `Wave Streaming Proof.pro` | `d54a1c8cf35b21fde5d7b0101f88fea9b2a2245c455a264dd7112b3325a7645c` |
| 入力 `Long Wave Source.wvp` | `addceecdc9c17b39d71632a4f7eff9e04ddbc96573dc4797f8e5bcb919dfb683` |

先行候補はSet Script Variableを移した `32f04e80…`。新候補を空の場所へ展開し、arm64と `codesign --verify --deep --strict`、フォーム描画ターゲットのコンパイル依存にJUCEヘッダーを含まないことを確認した。標準Releaseの160件と比較構成の159件のCTestが通過した。画面試験は候補ごとに個別の素材と設定を使い、診断用dylibで音声機器列挙を省いた。[候補と依存](../../local/juce-retirement-dec01/wave-streaming-form-candidate/) · [標準CTest](../../local/juce-retirement-dec01/wave-streaming-form-release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/wave-streaming-form-compat-ctest.log)

`Stereo.wvp` を開き、右クリックのWave ToolsからSample / Loop → Streaming...を押した。初期値はStatic、5000000、Preload audio。ApplyからCancel、Playback、Read-ahead、Prerollの順にTabで移り、Shift＋Tabで逆に進む。両一覧で候補を移動してEscを押すと元の値を保持し、親の取消し後はWaveが全バイト一致した。350×284 ptの窓は先行と同じ座標で開く。Applyにフォーカスの点線を描き、AppKitのAXでは入力・選択・ボタンの各辺が1 pt広い。英語2×の説明の字形上端は先行と一致し、未編集の数値の字形上端は8画素上だった。フォームの `--snapshot-wave-streaming` と通常画面は397,600画素中539画素、`--snapshot-alert-choices` と通常画面はPlaybackが49,280画素中42画素、Prerollが同126画素に差があり、RGB成分差はすべて最大1だった。[先行画面](../../local/juce-retirement-dec01/wave-streaming-form-baseline-en2/) · [英語2×とフォーム診断](../../local/juce-retirement-dec01/wave-streaming-form-diagnostic-en2/) · [Playbackの診断](../../local/juce-retirement-dec01/wave-streaming-form-playback-en2/) · [日本語2×のPreroll診断](../../local/juce-retirement-dec01/wave-streaming-form-preroll-ja2/)

英語2×で、−1と小数には範囲の警告、`9223372036854775808` には整数入力の警告を確認した。符号付き64ビット整数の上限 `9223372036854775807` は保存し、別起動で同じ値を表示した。日本語2×のStereoのStreaming／2500000／Load on demandと、英語2×の長尺素材のStreaming／2500000／Preload audioを保存して別起動で復元した。各WVPは先行候補の保存と全バイト一致した。独立したRIFF照合では変更は `wavh` に限られ、他のchunkの順序とPCM、長尺ProjectとSGPのハッシュを保持した。[不正値](../../local/juce-retirement-dec01/wave-streaming-form-invalid-en2/) · [上限値](../../local/juce-retirement-dec01/wave-streaming-form-max-en2/) · [Stereoの保存と復元](../../local/juce-retirement-dec01/wave-streaming-form-save-ja2/) · [長尺Waveの保存と復元](../../local/juce-retirement-dec01/wave-streaming-form-long-en2/) · [RIFF照合](../../local/juce-retirement-dec01/wave-streaming-form-candidate/verification.json)

日英1×でもTab順と取消しを照合した。フォームの初回生成を強制的に失敗させるとAppKitで状態を表示した。同じ画面の2×→1×→2×でフォームとPlayback一覧の再生成を個別に失敗させ、前フレームの保持と復旧後の全画素一致を確認した。Playback一覧の復旧後はPreroll一覧も開き、両方の選択値と素材を保持した。[英語1×](../../local/juce-retirement-dec01/wave-streaming-form-1x-en/) · [日本語1×](../../local/juce-retirement-dec01/wave-streaming-form-1x-ja/) · [フォームの初回失敗](../../local/juce-retirement-dec01/wave-streaming-form-initial-en2/) · [フォームの倍率変更](../../local/juce-retirement-dec01/wave-streaming-form-resize-en/) · [Playback一覧の倍率変更](../../local/juce-retirement-dec01/wave-streaming-form-popup-resize-en/)

各候補の保存後の長尺Projectを別プロセスで開いた。0〜21,504 tickの範囲WAVは48 kHz・16 bitステレオの672,000フレームで、先行候補と全バイト一致した。SHA-256は `74557731cf226dacc611b74afa54f7108176d796f5bfd3cf339199e3abe84c95`。診断用dylibを外し、MacBook Proのスピーカーを選んだ48 kHzの実機Core Audioで、再生・Stop・再演奏のWave発音および両Stop後のピーク0を確認した。新候補のPlay From Startは14秒で自然終了し、Waveの576,000フレームを読み込んだ。読み込み欠落、ルーティング欠落、描画期限超過、外部コールバック欠落はいずれも0件だった。物理ディスプレイ移動と音響録音・聴取は統合試験へ引き継ぐ。[範囲WAVと実機](../../local/juce-retirement-dec01/wave-streaming-form-audio/report.json)

共用経路の回帰では、Set Script Variableの3種類の確定・取消しと別起動時のInitialize、DLS Audition TargetのTabと診断、Export Audioのレート選択から保存パネルまでを再試験した。Export Audioの768〜5376 tick、44.1 kHzのWAVは前回の候補と全バイト一致した。[Script Variableの回帰](../../local/juce-retirement-dec01/script-variable-wave-streaming-regression-en2/) · [DLSの回帰](../../local/juce-retirement-dec01/dls-wave-streaming-regression-en2/) · [Export AudioのWAV](../../local/juce-retirement-dec01/export-range-wave-streaming-regression-en2/)
