# Wave Propertiesの配置元をReskia／AppKitへ移行

1b・段階2のWave PropertiesのPlacement Wave sourceを対象にした。浮動PropertiesとWave Track文書で共用する `WaveTrackEditor::placementSource_` の欄をReskia、一覧をReskiaで描画するAppKitの専用ビューへ接続した。選択変更は既存の `updatePlacementSource()` へ渡し、`change(false)` が既存の編集履歴と文書に反映する。[退役計画の1b・段階2](../plans/macos-juce-rendering-retirement-plan.md#1bの残りを外す順番) · [残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)

## 候補と素材

| 対象 | SHA-256 |
|---|---|
| 旧arm64実行ファイル | `44c8ca9f874fa9a90f60c5deb283f5ed74647c0838ad329328f1adb55de7835f` |
| 旧ZIP | `203414931b83863d04871ebeab1a006e334d6d87ed1f7c8b0a6f67607c42e776` |
| 新arm64実行ファイル | `fabf1529a8af591da0cccf5998021d1bc38f69b3c0d81b4d2942d3943680895a` |
| 新ZIP | `9cfa1d724c307697bffe698a5376dce8c1d0487e1dd0b245a123594047c70c86` |
| 固定Reskia動的ライブラリ（両候補） | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Layer Study.pro` | `1376b92ed981b76329d191304ab1c3c6761573f7546da15fcf617497d826e567` |
| `Layer Host.sgp` | `0b8a28bbb10f068f291474a7e3b2ac7e7fef917436058450aa05e982136cbbbf` |
| `Chime.wvp` | `2116f04765f0a15d863e75504d0b00dd7b783b98eaebddd997ce98adb5d1a7db` |
| `Pulse.wvp` | `3ddc4e7df0bb196ef36484d127dad6ebca770734845f00b4ca3ecf9500af6750` |

アドホック署名済みZIPを空の場所へ展開し、arm64と `codesign --verify --deep --strict` を確認した。標準Releaseの全160件とReskia無効の比較構成の全159件のCTestに合格した。[候補と署名の記録](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/wave-placement-source-native/>) · [比較用CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-wave-placement-source-ctest.log>)

## 通常操作と保存

同じ素材から旧・新別々の作業コピーを作り、`--open`、`--ui-settings`、`--monitor-probe` で起動した。画面比較では `PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を1にし、音声機器を使わない診断用dylibを指定した。Projectを開いて復元されたLayer Hostの横TimelineでWave Part 1を展開し、レイヤーbのChimeを選んでF11からWave Propertiesを開いた。

一覧でPulseへホバーしてEscを押すと、両候補ともChimeを保持し、配置元欄にフォーカスが戻った。Pulseを選んだ直後は欄にPulseが表示され、Open Waveは無効になった。Revert PlacementでChimeに戻り、Apply Placementで確定するとOpen Waveが有効になった。保存前の取消しと保留、Undo後の保存では元の4ファイルが一致した。Redo・別起動でもPulseを確認した。

保存済み `Layer Host.sgp` のSHA-256は両候補とも `a1b7acd3c5ee19268826b18a067a6fb7dd9c43507d51219a6885c8067a2b3df8`。独立したRIFF読み取りで、`DMSG/trkl/DMTK/wavt/wavp/wavi/wave/DMRF/guid` の16バイトがChimeの `dfdc5c98-024c-4835-9215-c6fd603a495c` からPulseの `b75f762f-dab6-47e6-a2c0-700580fab606` に変わった。配置の時刻・長さを含む他のチャンクと、Project・WVPは一致した。[操作・設定・比較のスクリプト](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/compare-placement-source.py>) · [日本語900 pt・1×の旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/placement-old-ja1b/>) · [同じ条件の新候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/placement-new-ja1/>)

## 配置・文字・診断PNG

英語1280 ptで欄は旧・新とも `688,439,305,19` pt、一覧は `688,458,305,28` pt。13 ptの2行が同じクリック領域で時刻欄の上に重なる。日本語900 ptでは欄が `460,356,305,19` pt、一覧が `460,375,305,28` pt。AXで選択済みのChimeと操作可能なPulseを確認した。英語2×の閉じた欄のChimeは旧・新とも85 pt、一覧の強調行は83 pt、Pulseは78 ptだった。閉じた欄の文字輪郭は2×で縦18画素から19画素になり、一覧の枠は新候補で `#757575` だった。差の総数は1×で欄5,795画素中392画素、一覧8,540画素中1,423画素、2×で欄23,180画素中913画素、一覧34,160画素中4,424画素だった。[日英の画像計測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/placement-floating-pixels.txt>) · [英語1280 pt・2×の旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/placement-old-en2/>) · [同じ条件の新候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/placement-new-en2/>)

`--snapshot-placement-wave-source` と `--snapshot-delay-ms 9000` で、開いた一覧のReskiaバッキングを直接PNGに書き出した。英語2×の実画面と診断PNGは610×56画素で、173画素のRGB差の最大値は1だった。PNGのSHA-256は `429f020b7cfe5c50a8a802af4418ad845294324470de607608c062589ef16d50`。標準Releaseで `useNativePopup()` が旧JUCEの `ComboBox::showPopup()` への切替を無効にし、`useNativeDisplay()` が閉じた欄を共有のReskia描画へ渡す。通常表示のログとAXで親AppKit窓内の一覧を確認した。欄の状態と座標を渡すJUCEのホストと、周囲のWaveフォームの既存部品は後続の対象に残る。[診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/placement-new-en2/diagnostic.png>) · [実行時ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/placement-new-en2/runtime.log>)

同じChimeを横Timelineでダブルクリックし、Wave Track文書の配置元も比較した。欄は `365,380,944,26` pt、一覧は `365,406,944,28` ptで、両候補とも `Chime.wvp: Chime` と `Pulse.wvp: Pulse` を表示した。マウスと下キー／ReturnでPulseを選び、Revert PlacementでChimeに戻ることを確認した。Pulseの文字幅は両候補で70.5 pt、画素差は欄98,176画素中852画素、一覧105,728画素中9,405画素。文書側の診断PNGと実画面は128画素に最大1のRGB差があり、PNGのSHA-256は `aee70724d6de552d425bdf8bcd6ed72a4a2b33b309f440ef98e6176c3c4e181d`。[旧候補のキー操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/placement-standalone-old-keys/>) · [新候補の操作と診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/placement-standalone-new/>)

## サーフェスの失敗と復旧

英語1280 pt・1×で `PRODUCER_APPKIT_WINDOWS` を設定せず、`PRODUCER_COMBO_SURFACE_FAILURE` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE` を `initial` にした。欄と独立AppKitパネルの初回作成失敗がログに出て、一覧はAppKitの状態表示からReskiaの2行へ復旧した。Esc、配置元の変更と保存・別起動まで実行した。[初回の状態表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/placement-new-initial/first-initial-02.png>) · [復旧した一覧](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/placement-new-initial/first-menu.png>) · [実行時ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/placement-new-initial/runtime.log>)

英語1280 ptで両変数を `resize` にし、親AppKit窓内で一覧を開いたまま同じ画面を2×→1×→2×に切り替えた。欄と一覧は前のReskiaフレームを保持し、復旧後の一覧34,160画素は切替前と一致した。Escで配置元欄へ戻り、変更・保存・別起動を確認した。倍率の異なる物理ディスプレイ間の移動は、同じ一覧を開いた状態と閉じた状態を統合候補で再試験する。[倍率の記録、画像とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/placement-new-resize/>)

## 固定範囲WAVと実機Core Audio

入力と保存後それぞれの作業コピーから `--export-audio`、`--export-begin 0`、`--export-end 6144`、`--smoke-test` で書き出した。いずれも48 kHz・16-bitステレオ、192,000 frames。ChimeのWAVは `981ea6133e467d9db633bba6744a3767e27a4dd0f6760919e33ee33290ed231f`、PulseのWAVは `81a451ad6fd4d968d0dae8ce2ee794cf847bc26fa0416fffb6d693121847bf10`。配置元によって音声は変化し、同じ配置元での旧・新WAVは全バイト一致した。

診断用dylibを外し、MacBook Pro内蔵スピーカーの48 kHz Core Audioで同じ4ケースを `--document-audio-probe`、`--require-waves` で再生した。各試行のcallbackは255回、再試聴を含むWave framesは56,832〜57,344。ピークはChimeで0.20384346、Pulseで0.15763751と旧・新で一致し、停止後は全試行で0だった。音響録音・聴取は同じケースの統合試験に引き継ぐ。[WAV、実機ログと集計](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-placement-audio/>)

## 次のWave Track文書

候補 `fabf1529…` の英語1280 pt・2×で、同じChimeから開いたWave Track文書に残る `Wave Part`、`Wave event`、`Project Wave source`、`Variation Mode` の旧一覧を確認した。候補は順に2件、2件、2件、5件。選択行の領域は高さ22 ptで各欄に重なった。すべてEscで現在値を保持し、4ファイルのSHA-256は操作前後で一致した。

空のPart 2を選んだとき、Wave event欄は空のまま有効で、クリックで欄の直下に `236,286,978,26` ptの空一覧を開いた。配置元欄が隠れ、Open Waveは無効、Insert at Cursorは有効だった。Part 1へ戻ってEvent 2を選ぶと現在の配置元にPulseを表示し、Project Wave sourceのPulse選択は挿入元だけを変えた。Variation ModeのNo RepeatをApply Settingsで確定し、保存・Undo／Redoを採取した。設定変更後の `Layer Host.sgp` は `b7afa64797dcbf2788e60c42501fa8c802baf48ffe16e6534cb6b3061992f9f1`。次はこの4欄の移行と再試験を行い、実際の挿入と別起動を照合する。共用の描画と提示はこの回で変更しておらず、今回の実機比較は配置元の浮動版・文書版と、文書側4欄の旧表示に絞った。[4欄のAXとEsc](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/placement-standalone-new/>) · [空Part・選択・保存の比較基準](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-document-old-en2/>)
