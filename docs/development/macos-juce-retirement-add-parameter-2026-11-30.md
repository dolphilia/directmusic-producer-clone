# Add ParameterのStage・Object・Parameter

2026-11-30（日本時間）。段階2・1b。Add Parameterの3欄を `ClassicComboPaint`、候補を `ClassicChoicePopup` の専用NSViewで描く。StageとObjectはメニュー、Parameterは選択一覧として入力とアクセシビリティを扱う。一覧が収まる場合はAdd ParameterのAppKitウィンドウ内に置く。初回試作では既存のJUCEウィンドウの下に置いた候補がアクセシビリティツリーに出なかったため、製品のAppKitホストに切り替えた。DMOs／Toolsの切替、Stage・Object・PChannels・Parameterの連動、確定は既存の編集処理に渡す。[ダイアログ](../../apps/desktop/src/editors/AddParameterDialog.h) · [候補一覧の描画](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm)

## 候補と入力

| 対象 | SHA-256 |
| --- | --- |
| 旧候補の展開済みarm64実行ファイル | `c05308b12cecde4953241da9dec3861e373a3f17fc09af3aed7112d240d6e28b` |
| 新候補の展開済みarm64実行ファイル | `84f6ef2c2302fa4f52438d76614fb4f96c06e20028e458edd8758fdb1bf43f44` |
| 新候補のアドホック署名済みZIP | `3688cfb20bed2ceff9bf1df765ac6e63e8cc73ee79a695e05b4a41fbfd7d6017` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Param Proof.pro` | `5e1823df85497975f85a51761dbbc87e9db2594fa1d7eb47a01dc880f03e9fe4` |
| 2個目のVelocity Toolを追加した `Velocity Arrangement.sgp` | `a71c458fd5bac3af074e6be039791e6d02c259ef6991b94590fc053dff82d997` |
| `Case.pro` | `8c6a27cef1f122f5672b442a81f74af5d1eca099155666d4676ee1b5bcaf583f` |
| Feedbackのレーンを取り除いた `SfxAlarm.sgp` | `9bae2902087344ec7211444e09655cbb9722aac0ed57b9b53e1c04badd2e3a51` |

展開先でarm64と `codesign --verify --deep --strict` を確認した。標準Releaseの全160 CTest、Reskiaなしの比較構成の全159 CTestに合格した。画面試験では `--open`、`--ui-settings`、`--monitor-probe` で別々の素材コピーを開き、`PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を1にした。画面とWAVの比較では診断用ライブラリでCore Audio機器の列挙を省いた。素材は受入済みParameter ControlとEchoの作業コピーから作った。[候補の署名とハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/add-parameter-release/sha256.txt>) · [標準ReleaseのCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/add-parameter-release/ctest.log>) · [比較構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-add-parameter-release-ctest.log>) · [素材の変更手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/add-parameter-fixtures.cpp>)

## 操作と保存

`Param Proof.pro` のTreeで `Velocity Arrangement.sgp` を開き、Velocity曲線を右クリックして `Add New Parameter...` を選んだ。DMOsの初期StageはSegmentのAudioPath、ObjectはWaves Reverb / Buffer 2で、ParameterとOKは無効だった。Stageの一覧をEscで閉じるとStage欄へ戻り、下キーとReturnでPerformanceのAudioPathを選ぶとObjectがWavesReverb、ParameterがInGainになった。Toolsを選び、SegmentのToolGraphとSegmentのAudioPath内のToolGraphを切り替えた。SegmentのToolGraphで2個目のVelocity Toolを選ぶとPChannelsに10、ParameterにVelocity Gainが出た。親のCancelで素材を保持し、開き直して確定し、Undo／Redo、保存と別起動を照合した。別起動後のTimelineにPChannel 10のVelocityが表示された。[旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/add-parameter-tools-old-en2-check/>) · [新候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/add-parameter-tools-en2-release-matrix/>)

`Case.pro` の `SfxAlarm.sgp` ではEcho曲線から同じメニューを開いた。ParameterはWetDryMixとFeedbackの2行。下キー後のEscでWetDryMixを保持し、開き直してFeedbackをクリックしてOKを押した。Undo、Redo、保存と別起動を照合した。旧・新の保存SGPはToolsが `22a46ed3a563a2ee22480612d17ee437315f9e2b6313571f9425ac3d5ebb1f02`、Echoが `0287c25ca3757006a0b08c1b152cd262d683820afd393ab63c4f570b68f4c8e0` でそれぞれ全バイト一致した。独立RIFF読取でPChannel 10のVelocity GainとPChannel 11のEcho Feedbackを各1件追加したことを照合した。[旧候補のEcho](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/add-parameter-echo-old-en2/>) · [新候補のEcho](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/add-parameter-echo-en2-release-matrix/>) · [独立RIFF読取](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/add-parameter-riff.py>)

## 配置・文字・診断PNG

英語1280 pt・2×でStageの一覧は `583,394,279,28` pt、ツールのObjectは `583,424,279,24` pt、ツールのParameterは `584,484,277,15` pt。AXから取得した候補行と画面の枠が旧・新で同じ位置にあり、一覧が親ダイアログ内の次の欄に重なった。Stageの2行目で文字幅は両候補とも182 pt。Stage一覧の31,248画素中6,173画素に輪郭と外枠の差が出た。日本語900 pt・1×ではTools、日本語900 pt・2×ではEchoの操作、保存と別起動を照合した。[画素計測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/add-parameter-pixels.txt>) · [日本語1×のTools](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/add-parameter-tools-ja1-release-matrix/>) · [日本語2×のEcho](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/add-parameter-echo-ja2-release-matrix/>)

`--snapshot-add-parameter` でStageを開いたダイアログを採取した。診断PNGのStage一覧と同じ位置の実機キャプチャを比較すると、31,248画素中294画素に最大1のRGB差が出た。AXウィンドウの一覧と実行ログでは、Stage、Object、Parameterを同じAppKit親窓で提示したことを確認した。[診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/add-parameter-tools-en2-release-matrix/diagnostic.png>)

## サーフェス作成失敗と復旧

初回失敗は `PRODUCER_COMBO_SURFACE_FAILURE` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE` を `initial` にして再現した。この試行は `PRODUCER_APPKIT_WINDOWS` を設定せずに起動した。StageのAppKitの状態表示 `Choices unavailable` と後続のReskia再描画を撮影した。復旧後にToolsのPChannel 10を選び、保存と別起動を照合した。[初回の状態表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/add-parameter-default-host-initial/dmo-stage-initial-03.png>) · [復旧と保存の記録](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/add-parameter-default-host-initial/>)

`resize` の試行では、同じ画面の2×→1×→2×をStageとEchoのParameterの一覧を開いた状態でそれぞれ行った。欄と一覧で前のReskiaフレームを保持したログを確認した。2×復帰後、Stageの31,248画素とParameterの31,024画素は切替前の画像と一致した。復旧後にFeedbackを確定し、Undo／Redo、保存、別起動まで照合した。異なる倍率の物理ディスプレイ間の移動は統合試験へ引き継ぐ。[倍率往復の画像とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/add-parameter-echo-resize/>)

## 共用一覧と固定範囲WAV

`EditPosition.sgp` のSequence Track Groupで共有する一覧の確定・取消し、Undo／Redo、保存、別起動を再試験した。`ClassicChoicePopup_mac.mm` のコンパイル依存にJUCEヘッダーは出ていない。[Track Groupの回帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/add-parameter-track-group-regression/>) · [コンパイル依存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/add-parameter-release/modal-choice-deps.txt>)

Velocity Gain追加後の0〜6,144 tickは48 kHz・16-bitステレオ384,000 frames、SHA-256は旧・新とも `39e52b68d5c2153ffc3cf2a33acda29d44f70bcd18222b46437908b710297145`。書き出し用のコピーには、両候補で同じDLSコレクションを解決できるよう既存GUIDの参照に `Velocity PCM.dlp` の相対名を補った。Feedback追加後の0〜2,248 tickは70,237 frames、SHA-256は両候補とも `2a235dc21d08c6f10566a94086ef324b41f9e57c4fd53730ddb1723dc712983c`。この範囲ではオフラインWAVを照合し、Core Audio実機の演奏は統合試験へ引き継ぐ。[Velocity GainのWAV](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/add-parameter-wav-tools-resolved/>) · [EchoのWAV](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/add-parameter-wav-echo/>)

## 次のSequence Controller

英語1280 pt・2×の同じ候補で、`Windows Focus Baseline.pro` の `EditPosition.sgp` を開いた。PChannel 1のCC欄を右クリックして `Add New CC Track...` を選ぶと、Controller欄は `PBend - create` だった。旧経路の一覧は親の外に伸びる `597,460,244,206` pt。Endで111〜127が表示され、EscでController欄にフォーカスが戻った。親のCancel後、素材のSHA-256を照合した。[次の素材・一覧と取消し](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/add-parameter-next-controller/>)
