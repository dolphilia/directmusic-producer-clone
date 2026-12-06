# トラックPropertiesの共用Flagsフォームの描画退役

2026-12-02（日本時間）、段階2。共用 `TrackPropertiesPanel` のFlagsで使うPlayback、Control、Compose、Transitionの枠と、13個のチェック、3個のラジオをReskiaへ移した。標準構成は専用 `FlagsForm` をAppKitに提示し、既存のチェックとラジオがヒット領域、フォーカス、アクセシビリティ、確定イベントを仲介する。Parameter ControlのTransition枠は見出しのチェックと文字の位置で上罫線を切る。比較構成では従来のグループ枠とチェック・ラジオを描く。[フォームと接続](../../apps/desktop/src/editors/ProducerProperties.cpp#L4433) · [共用の枠とチェック・ラジオの描画](../../apps/desktop/src/appearance/PropertyFrame.cpp)

## 候補と素材

先行候補はTrack Group Assignmentの共用フォーム移行後の `225bad0c…`。候補ごとに独立したProjectの作業コピーを開いた。標準ReleaseのCTest 160件、比較構成159件が通過した。アドホック署名済みZIPを空の場所へ展開し、arm64と署名を確認した。共用の `PropertyFrame.cpp` のコンパイル依存にJUCEヘッダーは含まれない。[候補とハッシュ](../../local/juce-retirement-dec01/track-flags.0Exwdf/sha256) · [標準CTest](../../local/juce-retirement-dec01/track-flags.0Exwdf/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/track-flags.0Exwdf/compat-ctest.log) · [コンパイル依存](../../local/juce-retirement-dec01/track-flags-proof.LyQ2sq/paint-deps.txt)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `00c6a43a08142f99253bcce69ca59f02460c5052654f7484d7febd7b1fbfae21` |
| アドホック署名済みZIP | `edf8cb5d74860138624ecff1e87a78dd57c6bbe837ed2120eb353057beac92af` |
| 入力 `Param Proof.pro` | `5e1823df85497975f85a51761dbbc87e9db2594fa1d7eb47a01dc880f03e9fe4` |
| 入力 `Velocity Arrangement.sgp` | `474a7a7009da1a41210759ba3c9e5707fc7f949e8ad32d447f3dcdfe7834f8c0` |
| 入力 `Windows Focus Baseline.pro` | `5af8367449ffdbb4ce9c66e6d34201bb96b19c8886df48c14a734184f3d9092e` |
| 入力 `EditPosition.sgp` | `5e89930a86d29878499001fc5aa84841f235cd88464d9134824db26079d07495` |

## 操作と表示

`Velocity Arrangement.sgp` のVelocityトラック見出しからF11を押し、Flagsを開いた。Enable Controlをクリックしても値は維持された。TabでEnable Play、Use Clocktimeへ移り、Shift＋TabでEnable Playへ戻った。マウスを押した間はEnable Playのチェックを維持し、放すと解除された。Spaceでオンとオフを切り替え、Undo／Redoでオン／オフ、保存後の別起動でオフを確認した。[操作手順](../../local/juce-retirement-dec01/track-flags-proof.LyQ2sq/verify-flags.py) · [英語の画面と操作](../../local/juce-retirement-dec01/track-flags-proof.LyQ2sq/native-parameter-en/) · [英語の診断PNG](../../local/juce-retirement-dec01/track-flags-proof.LyQ2sq/native-parameter-en/diagnostic.png)

英語1×／2×で16コントロールのAX矩形・値・有効状態が先行候補と一致した。2×で通常表示のFlags領域201,420画素中23,541にRGB差があった。Enable Playのチェック枠576画素中57にチェックマークの描画差があり、最大差は18だった。押下中は最大差15、オフのチェック枠と無効のOverride Allのチェック枠は全画素一致した。[英語の画素比較](../../local/juce-retirement-dec01/track-flags-proof.LyQ2sq/pixels-parameter-en.txt)

日本語1×／2×でも16コントロールのAX矩形・値・有効状態が一致した。最小高200 ptでは両候補で最後のラジオが一部切れ、ホイール操作で位置は変わらなかった。浮動窓の高さを284 ptに広げて最後のラジオを表示し、画面とAXを照合した。通常2×ではFlags領域201,420画素中24,061にRGB差があり、チェック枠の差は英語と同じだった。拡大した状態でマウスとキーの操作、履歴、保存と別起動を確認した。[拡大を含む操作手順](../../local/juce-retirement-dec01/track-flags-proof.LyQ2sq/verify-expanded-flags.py) · [日本語の画素比較](../../local/juce-retirement-dec01/track-flags-proof.LyQ2sq/pixels-parameter-ja.txt) · [拡大後の画面](../../local/juce-retirement-dec01/track-flags-proof.LyQ2sq/native-parameter-ja-expanded/expanded.png) · [日本語の診断PNG](../../local/juce-retirement-dec01/track-flags-proof.LyQ2sq/native-parameter-ja-expanded/diagnostic.png)

`EditPosition.sgp` のSequenceトラックの見出しから開くFlagsでも、英語2×でAX矩形・値・有効状態、Tabでの無効項目の通過、マウスとSpaceによるオン／オフ、Undo／Redoと別起動を確認した。通常表示のFlags領域232,064画素中25,048にRGB差があり、無効チェックの枠は全画素一致した。[Sequenceの画面と操作](../../local/juce-retirement-dec01/track-flags-proof.LyQ2sq/native-sequence-en/) · [Sequenceの画素比較](../../local/juce-retirement-dec01/track-flags-proof.LyQ2sq/pixels-sequence-en.txt)

## 独立RIFF検査

保存した両SGPとProject一式はそれぞれの先行候補と全バイト一致した。Velocityは `trkx` のオフセット1880でビット `0x10` が解除され、`0x38` から `0x28` に変わった。Sequenceの入力は暗黙の `0x38` で、保存時に対象の `trkh` の直後へ `0x28` の `trkx` が追加された。独立RIFF検査で他のチャンクの内容が一致した。[検査スクリプト](../../local/juce-retirement-dec01/track-flags-proof.LyQ2sq/riff-flags.py) · [検査結果とSHA-256](../../local/juce-retirement-dec01/track-flags-proof.LyQ2sq/saved-riff.txt)

| 保存SGP | SHA-256 |
| --- | --- |
| `Velocity Arrangement.sgp` | `3ec0c2e9f794aaffd591f28b859f864fb147d34d975b13b4475bf0247bf28f3a` |
| `EditPosition.sgp` | `145fa8ebbe091fb58f36e7f9fdc221b0537782655a8040bd44a5247270794bf1` |

## サーフェス作成失敗と復旧

`PRODUCER_TRACK_FLAGS_SURFACE_FAILURE=initial` でAppKitの状態表示、`resize` で同じディスプレイ上の2×→1×→2×の切替時に前フレームの保持をログで確認した。復旧後、初回試行の2×と倍率変更試行の1×／2×で、Flagsの可視領域が通常時と全画素一致した。どちらもEnable Playの操作、保存、再起動まで通し、保存SGPは通常時と全バイト一致した。[失敗と復旧の画面比較](../../local/juce-retirement-dec01/track-flags-proof.LyQ2sq/fault-flags-pixels.txt)

## 音声

VelocityのEnable Playを切った保存Projectを別起動し、0〜6,144 tickを48 kHzのステレオ16-bit WAVに書き出した。384,000フレームのWAVは先行候補と全バイト一致した。SHA-256は `c4201a7d5e96715a95cb408da027a586328c6b8858a14a9e774599ebe7cd93b4`。フラグを変更する前のWAVのSHA-256は `39e52b68d5c2153ffc3cf2a33acda29d44f70bcd18222b46437908b710297145` で、変更前後の音声に差が出た。新候補の48 kHz Core Audio callbackは初回26,624フレームのDLS生成、再演奏と停止後2回のピーク0を記録した。音響録音・聴取と倍率の異なる物理ディスプレイ間の移動は統合試験へ引き継ぐ。[WAVとCore Audioの手順](../../local/juce-retirement-dec01/track-flags-proof.LyQ2sq/audio-flags.zsh) · [WAVの照合結果](../../local/juce-retirement-dec01/track-flags-proof.LyQ2sq/audio.log) · [Core Audioの結果](../../local/juce-retirement-dec01/track-flags-proof.LyQ2sq/audio/native/core.json)

## 保管と次の比較基準

署名済み候補、再現素材、画像、保存SGP、WAVと実機再生ログをCT2000X8に保管した。コピー先の署名、保存値、全ファイルのSHA-256を照合した。[保管台帳](../../local/external-storage/juce-retirement-track-flags-2026-12-02.tsv)

同じ新候補で、Chordmap候補0件の `Project2.pro` の `Segment1.sgp` を開き、Chordmapトラックの名前側の見出しを選んでF11を押した。次に移行する「Track Group Assignment」で32個のチェックが有効、Group 1だけがオンであることと、表示前後のProject一式のハッシュが一致することを確認した。[次の比較基準の画面とAX](../../local/juce-retirement-dec01/track-flags-proof.LyQ2sq/next-group-confirmed/) · [Chordmap素材の来歴](macos-juce-retirement-property-references-2026-11-30.md)
