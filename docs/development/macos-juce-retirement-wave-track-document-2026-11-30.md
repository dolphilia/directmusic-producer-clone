# Wave Track文書の候補欄をReskia／AppKitへ移行

1b・段階2でWave Track文書のWave Part、Wave event、Project Wave source、Variation Modeを移した。4欄の状態と座標は `WaveTrackEditor` から渡し、閉じた欄は固定Reskiaの `ClassicComboPaint`、一覧は `ClassicChoicePopup` で描いてAppKitに提示する。DLS CollectionとWave Toolsで確認した22 ptの候補行、選択行の位置調整、無効な空一覧を再利用した。Wave Propertiesの配置元欄は先行回の描画経路を使う。[退役計画](../plans/macos-juce-rendering-retirement-plan.md#1bの残りを外す順番) · [配置元欄の受入](macos-juce-retirement-wave-placement-source-2026-11-30.md)

## 候補・素材・設定

| 対象 | SHA-256 |
|---|---|
| 旧arm64実行ファイル | `fabf1529a8af591da0cccf5998021d1bc38f69b3c0d81b4d2942d3943680895a` |
| 旧ZIP | `9cfa1d724c307697bffe698a5376dce8c1d0487e1dd0b245a123594047c70c86` |
| 新arm64実行ファイル | `98df8378a20f082022888022b33fafd6bfcc3334c2e44f955ab6618055fe267c` |
| 新ZIP | `e42ffcd7d62727d085d288521c1b12a6f3b2a9b3b7c37b7c69cef3d4bb09f70a` |
| 固定Reskia動的ライブラリ（両候補） | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Layer Study.pro` | `1376b92ed981b76329d191304ab1c3c6761573f7546da15fcf617497d826e567` |
| `Layer Host.sgp` | `0b8a28bbb10f068f291474a7e3b2ac7e7fef917436058450aa05e982136cbbbf` |
| `Chime.wvp` | `2116f04765f0a15d863e75504d0b00dd7b783b98eaebddd997ce98adb5d1a7db` |
| `Pulse.wvp` | `3ddc4e7df0bb196ef36484d127dad6ebca770734845f00b4ca3ecf9500af6750` |

アドホック署名済みZIPから空の場所に展開し、`lipo -archs` と `codesign --verify --deep --strict` で確認した。標準Releaseの全160件、Reskia無効の比較構成の全159件のCTestに合格した。旧・新は同じ素材から別コピーを作り、`--open` と `--ui-settings`、`--monitor-probe` で起動した。通常の画面比較では `PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を1にし、音声機器を列挙しない診断用dylibを指定した。[候補・ビルド・CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/wave-document-native/>) · [比較構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-wave-document-ctest.log>)

## 操作・編集・保存

1. Project起動で復元されたLayer Hostの横TimelineでWave Part 1を展開し、レイヤーbのChimeをダブルクリックしてWave Track文書を開いた。Wave Partを開いてEscで元の欄に戻り、Part 1が保持されたことを確認した。
2. Part 2を選ぶとWave eventは空で有効、Open Waveは無効、Insert at Cursorは有効になり、Placement Wave sourceが隠れた。Wave event欄を開くと、欄の直下に選択不能の空一覧が出た。Escで閉じ、Part 1へ戻してEvent 2を選ぶと配置元は `Pulse.wvp: Pulse` だった。
3. Project Wave sourceで下キーとReturnを使ってPulseを選んだ。現在の配置元を保持したまま挿入元が変わった。Variation ModeでNo Repeatを選び、Apply Settingsで確定した。保存、Undo／Redoと各段階のファイルを照合した。確定前のファイルは4つとも入力と一致した。
4. 空のPart 2を選び、PulseをInsert at Cursorで挿入した。Part 2にEvent 1とPulseが現れ、保存後のUndoでPart 2が空になり、RedoでPulseに戻った。別プロセスでWave Trackを開き直し、Part 1のNo RepeatとPart 2のPulseを確認した。

両候補の保存SGPは全バイト一致した。No Repeat設定後のSHA-256は `b7afa64797dcbf2788e60c42501fa8c802baf48ffe16e6534cb6b3061992f9f1`、挿入後は `e3b9f1485121290e990a369412b122f2ec6c8383cd8c06df5c346c6572743fe9`。独立RIFF検査では、設定変更はPart 1の `waph` のmode 0→3、挿入はPart 2（PChannel 2）へのWave event 1件だった。時計時刻は開始4,166,667・長さ10,000,000（ともに100 ns単位）、オフセット0、Variation mask 1、参照はPulseの `b75f762f-dab6-47e6-a2c0-700580fab606`。挿入時のカーソルは640 tickだった。[英語1280 pt・2×の旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-document-old-full-en2/>) · [同じ条件の新候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-document-new-full-en2/>) · [独立RIFF検査](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-document-riff-en2.json>)

## 配置・文字と診断PNG

英語1280 pt・2×でWave Partの欄は両候補とも `236,138,844,24` pt、選択中のPart 1の行は `236,138,844,22` ptだった。Part 2が選択中は一覧の上端が22 pt上がり、Part 2の行を欄に重ねた。空のWave eventは直下の `236,286,978,26` ptで、内容は無効だった。Wave event、Project Wave source、Variation Modeも22 ptの行が対応する欄と背後の文書部品より上に重なった。英語2×で閉じたWave Partの文字幅は183 pt、一覧のPart 2は146 pt、No Repeatは49.5 ptで旧・新が一致した。画素差はWave Part欄81,024画素中2,276画素、一覧162,048画素中2,926画素、空のWave event一覧101,712画素中626画素だった。[画像と計測値](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-document-en2-pixels.txt>)

同じ英語1280 ptの1×でも通常の選択、挿入、保存と別起動を照合した。Wave Partの配置は2×の論理座標と一致し、一覧の差は40,512画素中1,293画素だった。[英語1×の計測値](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-document-en1-pixels.txt>)

`--snapshot-wave-track-document-choices` と `--snapshot-delay-ms 9000` で開いたWave Part一覧のバッキングを直接PNGに書き出した。英語2×の画面と診断PNGは1,688×96画素、差が出た255画素のRGB差の最大値は1だった。PNGのSHA-256は `29094a5202da573fb156e92f510a2a8b87199d89c09521c66ffa464f5cea44c7`。標準Releaseは欄と一覧のJUCE描画を呼ばず、AXと描画ログで一覧が親AppKit窓内の専用NSViewに出ることを確認した。描画ターゲットの `ClassicComboPaint.cpp` と `ClassicChoicePopup_mac.mm` にJUCEのコンパイル依存は現れなかった。座標・値・通知を渡すホストと文書の周囲の部品は後続の対象に残る。[診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-document-new-full-en2/diagnostic.png>) · [描画のコンパイル依存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/wave-document-native/control-deps.txt>)

日本語900 ptの1×・2×でも同じ操作と保存・別起動を旧・新で照合した。Wave Partの欄は `236,138,464,24` pt、空のWave event一覧は `236,286,598,26` ptで一致した。空一覧の差は1×で15,548画素中276画素、2×で62,192画素中626画素だった。すべての条件で保存済みSGPのハッシュが一致した。[日本語1×の画素比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-document-ja1-pixels.txt>) · [日本語2×の画素比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-document-ja2-pixels.txt>) · [保存の全条件比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-document-riff-verified.json>)

日本語2×の空一覧も開いている面を直接撮影した。`--snapshot-delay-ms 18500` のPNGと画面は1,196×52画素で、7画素のRGB差の最大値は1だった。PNGのSHA-256は `fc1b73fe9ef8f4d5e3a71c7c288d9e53f59e87890b392be9d6b81d01affa9b31`。AXで選択不能な `(no choices)` を確認した。[空一覧の画面・診断PNGとAX](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-document-empty-diagnostic/>)

## サーフェスの失敗と復旧

英語1280 pt・1×で `PRODUCER_APPKIT_WINDOWS` を設定せず、`PRODUCER_COMBO_SURFACE_FAILURE` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE` を `initial` にした。欄と一覧の失敗をログで確認し、独立AppKitパネルでは状態表示からReskiaの候補行に復旧した。続けて同じ編集・挿入、保存と別起動を照合した。[失敗時の画像](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-document-new-initial/cancel-wave-part-initial-02.png>) · [復旧後の操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-document-new-initial/>)

両変数を `resize` にして、親AppKit窓内のWave Part一覧を表示したまま同じ画面を2×→1×→2×に切り替えた。欄と一覧は作成失敗時に前のReskiaフレームを保持した。2×復帰後は一覧162,048画素が往復前と一致し、Escのフォーカス復帰と編集・挿入・保存と別起動を確認した。物理ディスプレイ間の移動は統合候補で一覧を開いた状態と閉じた状態を再試験する。[倍率往復の画像・実行時ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-document-new-resize/>)

## 固定範囲WAVと実機Core Audio

No Repeatに起動ごとの選択差が入るため、音声比較用の別コピーでは各Partの有効Variationを1だけにした。選択方式、配置、参照とPCMは保存された値を使った。入力、No Repeat確定後、Pulse挿入後の0〜6,144 tickを `--export-audio` と `--export-begin 0 --export-end 6144 --smoke-test` で書き出した。すべて48 kHz・16-bitステレオの192,000 framesで、旧・新のWAVはケースごとに全バイト一致した。入力とNo RepeatのSHA-256は `981ea6133e467d9db633bba6744a3767e27a4dd0f6760919e33ee33290ed231f`、挿入後は `924b1bce8bde46ccbfd5bcb20a6897c6baa00f494b4678aea1d959fe14fddf7a`。挿入に伴う最初のPCM差は48 kHzの20,001 frameだった。

診断用dylibを外し、同じ6ケースをMacBook Pro内蔵スピーカーの48 kHz Core Audioで `--document-audio-probe` と `--require-waves` により照合した。全試行で再生・停止・再試聴が通り、callbackは254〜256回、Wave framesは55,808〜57,856だった。ピークは入力とNo Repeatで0.20384346、挿入後は両候補で0.29235366。停止後のピークは0だった。音響録音・聴取は統合試験に引き継ぐ。[WAV、実機結果と素材の調整ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-document-audio/>)

## 次のStyle Bands

候補 `98df8378…` の英語1280 pt・2×で `Style Designer Study.pro` のTreeから `Heartland Study.stp` を開いた。Style Bands欄は `512,137,212,20` pt、旧一覧は `512,157,212,24` ptで、AlternateとDefaultの2件を表示した。EscでフォーカスがStyle Bands欄へ戻り、Alternateを保持した。`Bandless Study.stp` では欄とDefaultチェックが無効だった。操作前後でProjectと素材のSHA-256が一致した。次はDefaultを選び、Defaultチェックで既定にする操作、取消し、履歴、保存と別起動を比較する。Bandsラベルと欄から開くコンテキストメニューも入口に対応づける。[Styleの候補・無効状態とハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/style-bands-document-baseline/>) · [先行比較の既定BandとBandless](macos-reskia-style-integration-2026-11-29.md)
