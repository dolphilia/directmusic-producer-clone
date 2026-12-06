# Wave Streaming・Script変数・DLS試聴プロファイルの候補欄

段階2の1bで、Wave StreamingのPlaybackとPreroll、Set Script VariableのType、Add／Edit DLS Audition TargetのDLS supportを共用の `AppOwnedAlertWindow::addClassicChoice` に接続した。WaveとScriptの欄を候補 `52fd1ba4…`、日本語幅を調整したDLSの欄を候補 `0d3f3dba…` で受け入れた。欄の形状と文字は `ClassicComboPaint`、一覧は `ClassicChoicePopup` の固定Reskiaで描き、AppKitの専用ビューへ提示する。選択した値はWaveの保存、Scriptの実行中の変数、DLS試聴設定を扱う既存処理へ渡す。共用の `--snapshot-alert-choices` は表示中のモーダルから一覧のReskiaバッキングを採取するようにした。[Wave](../../apps/desktop/src/editors/WaveEditor.cpp) · [Script](../../apps/desktop/src/editors/ScriptEditor.cpp) · [DLS](../../apps/desktop/src/appearance/DlsConditionsToolbar.cpp)

## 作業候補と素材

| 対象 | SHA-256 |
|---|---|
| 旧arm64実行ファイル | `722aaaab488d36bcf8f4080252e3d600b7642f0c15c6947d3a835ad4fff169ce` |
| 旧ZIP | `4e8bdc5533fe1244ec581456dab39177dc08a59d141f6cc0a2c805a927f9473a` |
| 作業中のarm64実行ファイル | `52fd1ba4eb843db9ede8b3b2e846291758e39d98597841f88d3bbd3abbd5c9e9` |
| 作業中のZIP | `2e41832a9f1be68e18a4cdd1d1d98ac3457f31c06e646aeca128e6d903efadb2` |
| 固定Reskia動的ライブラリ | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Stereo.wvp` | `f0d2b345ce494f446f9d43657b4a0b6e48a51398aaacbb9967924fc7b01a2e68` |
| `Script Audition Proof.pro` | `ead1ed65c105f12e4eb2d5e29aade2860f3e138e7bc7bfd432c50f5cc368f7e1` |
| `Scene Controller.spp` | `592b0a708c80d313680417528548d833e1853288b624614a5202904b88581e14` |
| `S3 Study.pro` | `a7fc6e9acbd3e6b7436051fe76b83928824a9f9e78aae90a7732feb524ec50af` |
| `S3 Collection.dlp` | `b43830ac490eeae3fa07346ead20012e33b83b4fa2e7d3f216ed3688d4fac105` |

署名済みZIPを空の場所へ展開してarm64と署名を確認した。標準ReleaseのCTest 160件とReskia無効の比較構成159件が成功した。欄と一覧を描くターゲットのコンパイル依存にJUCEヘッダーはなかった。表示比較では素材を候補ごとに複製し、`--open`、`--ui-settings`、`--monitor-probe` で起動した。AppKit窓・フレーム、Reskia部品・エディターとTraceを指定し、診断用dylibで機器列挙を省いた。[候補・署名・Releaseのログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-modal-choices-start/>) · [比較構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-document-modal-choices-start-ctest.log>)

## 英語1280 pt・2×

`Stereo.wvp` のWave文書を開き、右クリックのWave ToolsからSample / Loopへ入り、Streamingを開いた。Playbackの一覧をEscで閉じるとStaticを保った。Streaming、Load on demand、先読み2,500,000（100 ns単位）を選んで確定し、保存と別プロセスでの再表示を確認した。独立したRIFF読み取りで変更は `wavh` に限られ、先読み値とフラグ `0x0a` が一致した。旧・新の保存WVPは全バイトで一致し、SHA-256は `78f1d7eeca3ce4867b69309752991e3da8632d59ad01e2a032bf66e9a0bb80a5`。PlaybackとPrerollの一覧はともに280×44 ptで位置と候補行矩形が一致した。2×の画素差はPlaybackの936／49,280画素、Prerollの1,740／49,280画素だった。[Waveの操作・復元](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-wave-new-en2/>) · [独立RIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-wave-riff-en2.json>)

`S3 Study.pro` のDLS試聴ツールバーで `Fixture 44.1k` のEditを開いた。EscでLevel 2を保ち、再度開いてLevel 1を確定した。44,100 HzとLevel 1を別プロセスで確認し、Project一式のハッシュが一致した。旧・新の欄とリストの位置が一致し、リスト `52,199,322,64` ptの画素差は1,026／82,432画素だった。[DLSの旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-dls-old-en2/>) · [DLSの作業候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-dls-new-en2/>)

`Script Audition Proof.pro` の `Scene Controller.spp` を開き、Initialize後にVariablesのCountを選んでSet Variableを開いた。TypeのEscでNumberを保った後、BooleanのFalseを確定し、続いてTextの `Retirement text` を確定した。親ダイアログをキャンセルして同じ文字列を保持した。変数は実行中の状態で、ProjectとScriptは操作前後で同じバイト列を保ち、別プロセスでInitializeするとCountは7になった。Type一覧の位置・行矩形は両候補で一致し、71,680画素中1,191画素に差があった。作業候補の診断PNGは実画面と異なる82画素のRGB差が最大1で、SHA-256は `50b9cfff9d6d2e166be709957a695bbe851eaed8ba252d48387d445a6851daca`。[Scriptの旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-script-old-selected-en2/>) · [Scriptの作業候補と診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-script-new-selected-en2/>)

WaveのPlaybackとDLS supportも `--snapshot-alert-choices` と `--snapshot-delay-ms 13800` で一覧のバッキングから採取した。Waveは実画面と42画素、DLSは81画素で差があり、RGB差の最大値は1だった。PNGのSHA-256はWaveが `798e38f082c68ac6d1fbe002b1a0f7afd2279c7ef915c726bfdaad7246a11379`、DLSが `fd51d9a61bda77e20762067e0e8fabb403bb930d28e4f27c951e8688d6ac176c`。[Waveの診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-wave-diagnostic-en2/diagnostic.png>) · [DLSの診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-dls-diagnostic-en2/diagnostic.png>)

## 日本語の1×起動

作業候補で同じ通常操作を繰り返した。900 ptのWaveは確定した先読み値と設定を保存して別起動で開いた。DLSは900 ptで「DLS試聴対象を編集」からレベル1を選び、44,100 Hzを維持した設定を別起動で開いた。Scriptの初回の1×試験は1280 ptで、BooleanとTextの変更・取消し後、別起動でInitializeしてCount 7を確認した。[Wave](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-wave-ja1-new/>) · [Script](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-script-ja1-new/>) · [DLS](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-dls-ja1-new/>)

## 日英900／1280 pt・1×／2×の比較

Wave、Script、DLSを各4条件で旧・新両方から操作した。Scriptも日本語900 ptに揃え、Boolean、Text、親の取消しと別起動を再試験した。Waveの保存WVPは全条件で英語2×と同じSHA-256になった。DLSはEditで `Fixture 44.1k` をLevel 1へ変更した後、AddでLevel 2を選び、親の取消しを試した。再度Addから `Retirement 32k`、32,000 Hz、Level 2を作成した。選択中の新規設定と既存設定は別プロセスで復元し、旧・新ともProject一式のハッシュを保持した。[Scriptの日本語900 pt](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-script-matrix-new-ja1/>) · [DLSのAddとEdit](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-dls-add-new-en2/>)

比較した28組で欄・一覧の位置と寸法、および候補行のAX矩形が一致した。1×の画素差はWaveのPlaybackで429／12,320画素、Prerollで737／12,320画素、ScriptのNumberが選択中の一覧で540／17,920画素。DLS Editは英語で468／20,608画素、日本語で591／20,032画素だった。差の範囲は文字と選択印の周囲に収まった。[日英・倍率別の矩形と画素差](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-choice-pixels.txt>)

候補行内部の文字の画素幅を、選択印と罫線を除いて計測した。英語1×ではWaveのStreamingが旧・新49 px、ScriptのNumberが39／40 px、DLSのLevel 2が33／34 px。日本語2×のDLSの「レベル 2」は77／68 pxで、一覧の日本語を12.4 ptに調整した。この時点では閉じた欄が位置合わせ用の共用15.0 ptを使っていたため、閉じた欄の調整を後続候補で行う。[調整前の文字幅](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-choice-text-widths.txt>)

調整後のarm64実行ファイルのSHA-256は `0d3f3dbaba9f304b7bb77cb799c07182d98b7643f181c627ddbb59ab5bc3b0f9`、署名済みZIPは `62d9a89f7495b2df806880edfa0bdedba088bbefd3e9b72afef47648c1386d94`。固定Reskiaは同じハッシュを保ち、標準Release 160件と互換構成159件のCTestが成功した。日本語900 ptで「レベル 2」の一覧の文字は旧・調整後ともに1×で39 px、2×で77 pxだった。欄・一覧・候補行の矩形も一致した。日本語2×で再採取した診断PNGは実画面の80,128画素中46画素に差があり、RGB差の最大は1、PNGのSHA-256は `18cfce8e5c1575befd4247248eac01ec47008990bb6d3f84928071f4e32a6868`。共用の描画に渡す日本語の文字サイズはDLS supportに限って変更した。[調整後の候補・ビルド・署名](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-modal-dls-aligned/>) · [一覧の文字幅](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-dls-aligned-widths.txt>) · [日本語2×の診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-dls-aligned-ja2-normal/diagnostic.png>)

## 初回と倍率変更時の復旧

候補 `52fd1ba4…` の英語1280 pt・2×で `PRODUCER_COMBO_SURFACE_FAILURE=initial` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE=initial` を指定した。Wave Playback、Script Type、DLS Editの各一覧で「Choices unavailable」を採取し、再描画後の選択と取消し、保存・設定保持と別起動まで確認した。[Waveの状態表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-wave-initial/initial-status.png>) · [Scriptの状態表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-script-initial/initial-status.png>) · [DLSの状態表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-dls-initial/initial-status.png>)

`PRODUCER_APPKIT_WINDOWS` を外して既定ホストで両方の失敗指定を `resize` に変更した。各一覧を開いたまま同じ画面上で2×→1×→2×に変更し、前フレーム保持をログで照合した。往復前後の2×画像はWaveが49,280画素、Scriptが71,680画素、DLSが82,432画素で全画素一致した。対象の操作と別起動も確認した。[前フレーム保持と復旧後の画素比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-recovery-evidence/resize-pixels.txt>)

DLSの調整後の候補でも日本語900 pt・2×で初回失敗と倍率往復を試した。初回の状態表示を採取し、倍率往復後には80,128画素が一致した。両試験とも既存の44,100 Hz／Level 1と、復旧後に追加した32,000 Hz／Level 2の選択と設定を別起動で確認した。[調整後の初回失敗](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-dls-aligned-ja2-initial/>) · [調整後の倍率往復](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-dls-aligned-ja2-resize/>)

後続の候補 `3a26813c…` では、位置合わせする閉じた欄にも12.4 ptを適用した。日本語900 pt・2×の「レベル 2」は旧候補77 px、変更前93 px、再調整後77 pxで、左端の差は1 pxだった。AddとEditで選択・取消し・設定値、別起動を再試験した。[閉じた欄の比較と設定の復元](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/entry-modal-dls-final-face-ja2/>) · [候補のSHA-256と署名](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/styleplayer-transition-aligned/>)

## 固定範囲WAVと実機Core Audio

`Wave Streaming Proof.pro` の作業コピーで `Long Wave Source.wvp` を開き、Staticを経てStreamingに戻した。Load on demandを一度選び、Preload audioへ戻して先読み2,500,000（100 ns単位）を保存した。旧・新のWVPは全バイト一致し、別プロセスでも値を確認した。WVPのSHA-256は `091f2f390455d87e37d5b774580e780f73c9c0358cd029294e1e1b83cc45647e`。別プロセスの固定範囲0〜21,504 tickの48 kHz・16-bitステレオWAVは672,000フレーム。旧・新のSHA-256はともに `74557731cf226dacc611b74afa54f7108176d796f5bfd3cf339199e3abe84c95`。[旧候補でのWave編集](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-wave-audio-edit-old/>) · [新候補でのWave編集](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-wave-audio-edit-new/>) · [先行試験の素材](reconstruction-r4-wave-streaming-2026-11-11.md)

DLSの実機試聴は、作成した `Retirement 32k` 設定と条件付き `Bus PCM.dlp` を別プロセスで開いた。旧・新で試聴、停止、再試聴のDLSフレームを確認し、ピークは0.028854867443442で一致した。同じ設定で `Bus Routing Proof.pro` のTransportを再生した。固定範囲0〜3,072 tickのWAVは48 kHz・96,000フレームと44.1 kHz・88,200フレーム。各レートで旧・新が全バイトで一致し、SHA-256は順に `ef04e5d8f41a3163bf226bc5b718e0855af6634c3ba9769623945b61b333b720` と `7176e19ef963a335629e933577d6f366a780c4127b3dc0265e4990a68b3945e9`。[条件付き素材の先行試験](reconstruction-r7-dls-transport-2026-11-12.md)

WaveとDLSの再生・停止・再試聴は、診断用dylibを外し、MacBook Pro内蔵スピーカーの48 kHz Core Audioで実施した。Waveの旧・新のピークは0.005916426423937で一致した。全実行で停止後のピークは0だった。入力のハッシュ、試聴とTransportの実測値、書き出しを個別に保存した。物理ディスプレイ間の移動と音響録音・聴取は統合試験に引き継ぐ。[固定範囲WAVと実機の実行記録](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/document-modal-audio/report.json>)
