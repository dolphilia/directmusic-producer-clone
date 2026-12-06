# Wave Track PropertiesのTrack Group・Play order・Lock ID

2026-11-30（日本時間）。段階2・1b。Wave Track Propertiesの3欄を固定版Reskiaの `ClassicComboPaint` と `ClassicChoicePopup` に移した。15 ptの候補行を使用する。旧版と同じく親窓に収まるLock IDの短い一覧は欄の上に表示し、Track Groupの長い一覧とPlay orderは独立したAppKitパネルに表示する。現在値をアクセシビリティに通知し、選択は既存のWave PartとTrackの編集コマンドに渡す。[Wave Track Propertiesの実装](../../apps/desktop/src/editors/WaveEditor.cpp) · [AppKitでの一覧配置](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm)

## 候補と素材

| 対象 | SHA-256 |
| --- | --- |
| 旧候補の展開済みarm64実行ファイル | `ea64fdcbd1a5b61eaedfc375cb06f5e464d706ae3324ad721990725dff128603` |
| 新候補の展開済みarm64実行ファイル | `44c8ca9f874fa9a90f60c5deb283f5ed74647c0838ad329328f1adb55de7835f` |
| 新候補のアドホック署名済みZIP | `203414931b83863d04871ebeab1a006e334d6d87ed1f7c8b0a6f67607c42e776` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Layer Study.pro` | `1376b92ed981b76329d191304ab1c3c6761573f7546da15fcf617497d826e567` |
| `Layer Host.sgp` | `0b8a28bbb10f068f291474a7e3b2ac7e7fef917436058450aa05e982136cbbbf` |
| `Chime.wvp` | `2116f04765f0a15d863e75504d0b00dd7b783b98eaebddd997ce98adb5d1a7db` |
| `Pulse.wvp` | `3ddc4e7df0bb196ef36484d127dad6ebca770734845f00b4ca3ecf9500af6750` |

ZIPを空の場所に展開してarm64と `codesign --verify --deep --strict` を確認した。標準Releaseの全160件とReskia無効の比較構成の全159件のCTestに合格した。旧・新に同じ素材から別々の作業コピーを用意した。`--open`、`--ui-settings`、`--monitor-probe` で起動し、通常の画面比較では `PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を1にした。画面比較は音声機器列挙を省く診断用dylibを使用した。[候補とCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/wave-track-options-native/>)

## 通常操作と保存

1. `Layer Study.pro` を開き、横TimelineのWave Part 1の見出しを選択してF11でWave Track Propertiesを開いた。Track Group Assignmentを選び、32行を表示した。最終行へポインタを動かしてEscを押すと1を保持し、元の欄にフォーカスが戻った。編集中の浮動Propertiesの対象が継続するよう、編集試験ではTimelineのPartを選択してから開いた。
2. Groupを下キーとReturnで2に変更して保存し、Undoで1、Redoで2を確認した。Wave PartでPlay orderとLock IDの候補をそれぞれハイライトしてEscで閉じた。Play orderは `in order from first`、Lock IDは `<None>` を保持した。Play orderを `with no repeats` に変更し、Lock IDの `1 - create` を選ぶと1が設定された。開き直した一覧には既存の1と `2 - create` が出た。
3. Lock IDをUndoすると `<None>` に戻り、Redoと別起動で1、play orderの `with no repeats`、Group 2を復元した。旧・新の各保存段階が全バイト一致した。独立RIFF検査でWave Trackの `trkh` のgroup maskは1→2、Wave Partの `waph` のmodeは0→3、lockは0→1となり、その他のチャンクは入力と一致した。最終保存の `Layer Host.sgp` は `dc14b1d492e2cc7e029df64946c2f3eaa111853c48581dc9ca53cafd9eaff417`。

TreeでWave Track 2のPropertiesを開く入口も別に比較した。両候補ともGroup 2を確定した直後に `Layer Host Segment Properties` に戻り、Wave Track 2のPropertiesを開き直すとGroup 2を表示した。保存物は旧・新で一致した。TimelineでWave Partを選んでF11から開く入口では、編集後もWave Track Propertiesが表示された。[旧候補の操作と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-track-old-en2-timeline/>) · [新候補の操作と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-track-native-en2/>) · [Treeからの編集と復帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-track-tree-new/>) · [独立RIFF検査](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-track-riff-check.jsonl>)

## 配置・文字と診断PNG

英語1280 pt・2×でTrack Group欄は旧・新とも `726,460,59,19` pt、32行の一覧は `726,479,59,482` pt。短いLock IDの2行一覧は `885,526,91,32` ptで欄の上に重なり、Lock ID 1の作成後は3行が欄の下に出た。Play orderは `716,578,111,77` ptの独立パネル。旧・新の行のクリック領域は高さ15 pt、現在のLock IDの `1 - create` は文字幅42.5 ptだった。Group 2の数字は旧4.0 pt、新4.5 ptだった。画素差はTrack Groupの欄4,484画素中42画素、一覧113,752画素中3,598画素、短いLock IDの一覧11,648画素中1,740画素で、文字の輪郭と枠に現れた。[配置・文字・画素の比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-track-compare-en2.txt>)

`--snapshot-wave-track-choices` でTrack Groupの開いている一覧を採取した。実機撮影と同じ113,752画素中121画素でRGB差が最大1だった。実行ログにTrack GroupとPlay orderの独立AppKitパネル、短いLock IDの親AppKit窓を記録した。専用描画の `ClassicChoicePopup_mac.mm` と `ClassicComboPaint.cpp` のコンパイル依存にJUCEヘッダーはない。[診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-track-native-en2/diagnostic.png>) · [コンパイル依存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/wave-track-options-native/control-deps.txt>)

日本語900 pt・1×で旧・新の同じ入口、取消し、編集、保存・別起動を比較し、新候補の900 pt・2×でも再試験した。1×のTrack Group一覧は両候補とも `498,396,59,482` pt。28,438画素中1,448画素で数字の輪郭に差があった。日本語の `先頭から順番に`、`同じ項目を続けて選ばない`、`〈なし〉` を表示し、旧・新の保存物は一致した。[日本語1×の旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-track-old-ja1/>) · [日本語1×の新候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-track-native-ja1/>) · [日本語2×の新候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-track-native-ja2/>)

## サーフェス失敗と復旧

英語1280 pt・1×で `PRODUCER_APPKIT_WINDOWS` を設定せず、`PRODUCER_COMBO_SURFACE_FAILURE=initial` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE=initial` で初回失敗を再現した。幅59 ptの一覧にAppKitが `!` を表示し、Reskiaの32行に復旧した。復旧後にGroup、Play order、Lock IDの変更、保存・別起動まで確認した。[初回失敗の表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-track-initial/first-initial-01.png>) · [復旧後の操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-track-initial/>)

強制設定を `resize` にしてTrack Group一覧を開いたまま同じ画面で2×→1×→2×に切り替えた。欄と一覧は作成失敗時に前のReskiaフレームを保持し、2×復帰後の一覧113,752画素は切替前に一致した。Escのフォーカス復帰、変更・保存と別起動を照合した。物理ディスプレイ間の移動は統合試験に引き継ぐ。[倍率往復の画像とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-track-resize/>)

共用一覧の回帰として、Wave ToolsのSample / LoopとPCM Editを開き、取消し、PCM編集、Undo／Redo、保存と別起動を新候補で再試験した。[Wave Toolsの回帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-track-wave-tools-regression/>)

## 固定範囲WAVと実機Core Audio

編集済みの元データは旧・新で全バイト一致した。Auto Variationの初回比較では起動時に生成されるseedと `with no repeats` により同じファイルから異なるVariationが選ばれ、範囲WAVが一致しなかった。試聴の固定時間内に次の発音が入らず、編集後のCore Audioプローブも両候補で不合格だった。音声比較には元の保存物と別の作業コピーを用意し、Wave Partの有効Variationを1だけに絞った。Group、Play order、Lock ID、個別Waveの配置とPCMはそのまま使った。[初回Autoの結果](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-track-audio/unpinned-report.json>) · [比較素材の生成](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-track-fix-variation.cpp>)

固定した入力・編集後の0〜6,144 tickは旧・新とも48 kHz・16-bitステレオ、192,000 frames、SHA-256 `981ea6133e467d9db633bba6744a3767e27a4dd0f6760919e33ee33290ed231f` だった。診断用dylibを外し、同じ比較素材をMacBook Pro内蔵スピーカーの48 kHz Core Audioで再生した。4試行で初回と再試聴にWave framesがあり、停止後のピークは0だった。callbackは254〜255回、Wave framesの合計は56,832〜57,344だった。音響録音・聴取は統合試験に引き継ぐ。[固定範囲WAVとCore Audio実測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-track-audio-fixed/report.json>)

## 次のPlacement Wave source

同じ候補の日本語1280 pt・2×で `Layer Study.pro` のLayer Hostを開き、Wave Part 1を展開してレイヤーbのChimeをクリックした。F11のWave Propertiesで `Placement Wave source` を開くと、`Layer Study: Chime` と `Layer Study: Pulse` の13 ptの行を表示した。一覧は `688,458,305,28` pt。Pulseへポインタを動かしてEscを押すと、Chimeを保持して欄へフォーカスが戻った。作業コピーは入力と全バイト一致した。次はPulseを選択し、Apply Placementで確定するまでの状態、確定・Undo／Redo・保存と別起動を旧候補で採取する。[配置元の旧一覧と素材](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/wave-placement-source-baseline/>)
