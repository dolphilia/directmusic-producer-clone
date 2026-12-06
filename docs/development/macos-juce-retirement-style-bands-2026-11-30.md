# Style DesignerのStyle BandsをReskia／AppKitへ移行

1b・段階2で、Style DesignerのStyle Bands欄と一覧、Bandsラベル・選択欄から開くBandのコンテキストメニューを移した。閉じた欄は固定Reskiaの `ClassicComboPaint`、一覧とメニューは `ClassicChoicePopup` で描き、AppKitに提示する。選択、既定化、新規、開く、削除は既存のStyle文書の処理に渡す。通常の選択不能なBandlessでもBandsラベルからNew Bandを開ける。[退役計画](../plans/macos-juce-rendering-retirement-plan.md#1bの残りを外す順番) · [先行Styleの比較](macos-reskia-style-integration-2026-11-29.md)

## 候補・素材と起動設定

| 対象 | SHA-256 |
|---|---|
| 旧arm64実行ファイル | `98df8378a20f082022888022b33fafd6bfcc3334c2e44f955ab6618055fe267c` |
| 旧ZIP | `e42ffcd7d62727d085d288521c1b12a6f3b2a9b3b7c37b7c69cef3d4bb09f70a` |
| 新arm64実行ファイル | `1d122e8a817d5cf6585623aceb0706c0d7c90a135addfe4ecc819326fec6fb9f` |
| 新ZIP | `867b8dd17798dd5a1b2c57efa65d9855a25d89b1937f69e28eb54ace5111de1a` |
| 固定Reskia動的ライブラリ（両候補） | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Style Designer Study.pro` | `7f7735bb09569e1bf9aec6b373c615599fc91c233fd85a81f7b741f5d74dad4b` |
| `Heartland Study.stp` | `2d1c4368c5be835773bffe3cd9fdb11c01f381c40a8a4c5dbc76a1a68313c685` |
| `Bandless Study.stp` | `4491de5bbd997d5a8ae768e610390977d9e9181341997887b076e10eb52d3f08` |
| `Style1.stp` | `75f9a58169fb5bde9a17917918b47a804e798572a8a27afc92c8850ccaedf5a4` |

アドホック署名済みZIPから空の場所に展開し、`lipo -archs` と `codesign --verify --deep --strict` で照合した。標準Releaseの全160件、Reskia無効の比較構成の全159件のCTestに合格した。旧・新それぞれに作業コピーを用意し、`--open`、`--ui-settings`、`--monitor-probe` で起動した。通常の画面比較では `PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を1にし、音声機器を列挙しない診断用dylibを指定した。[候補・ビルド・CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/style-bands-aligned/>) · [比較構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-style-bands-aligned-ctest.log>)

## 通常操作・既定Bandと保存

`Style Designer Study.pro` のTreeから `Heartland Study.stp` を開き、Style BandsのAlternateとDefaultを照合した。Escで欄にフォーカスが戻り、Alternateを保持した。Bandsラベルの右クリック、Style Bands欄の右クリックとShift+F10は、いずれもNew Band、Open Band、Delete Bandを表示した。Escで閉じた後は現在値と素材のハッシュが一致した。`Bandless Study.stp` では欄とDefaultチェックが無効で、Bandsラベルの右クリックはNew Bandだけを表示した。

一覧で下キーとReturnでDefaultを選ぶと、既定を示すチェックはオフだった。Defaultをチェックして保存し、UndoでAlternate、RedoでDefaultを復元した。別プロセスでStyleを開き直し、Defaultの選択とチェックを確認した。保存STPのSHA-256は両候補とも `10cb15ad31f2825e2732e621f0426200ae9d1e503d07f4028f67c86fe711561f`。独立RIFF検査で2つの `RIFF DMBD` の順が `Alternate, Default` から `Default, Alternate` に変わり、Bandの内容、テンポ112 BPM、その他のチャンクとファイルを保持したことを確認した。[英語1280 pt・2×の旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/style-bands-old-full-en2/>) · [同条件の新候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/style-bands-aligned-en2/>) · [独立RIFF検査](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/style-bands-riff-final.json>)

別の作業コピーで、欄のメニューからOpen Bandを押すと `Band: Heartland Study - Alternate` が開き、子窓を閉じるとStyleへ戻った。Delete BandでAlternateを削除して保存し、Undoで元のファイルと一致した。削除後のSHA-256は旧・新とも `ae1e5436e37f77d62d6e64d75acedabdb7e5d31b5eba57c40a874bd034fa10da`。BandlessのBandsラベルからNew Bandを押すとBand 1が開き、子窓を閉じてUndoすると欄とDefaultチェックが無効な状態に戻った。[メニュー3操作の旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/style-bands-context-old-verified/>) · [メニュー3操作の新候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/style-bands-context-aligned/>)

## 配置・重ね順・診断PNG

英語1280 pt・2×の欄は旧・新とも `512,137,212,20` pt、通常一覧は `512,157,212,24` ptで行高11 ptだった。Bandsラベルから開いたコンテキストメニューは `494,148,98,55` pt、欄の右クリックは `618,148,98,55` pt、Shift+F10は `512,157,98,55` ptで行高17 pt。Bandlessのコンテキストメニューは `494,148,88,21` ptで一致した。旧候補ではメニューの一部をStyleの表見出しが覆った。新候補では親AppKit窓の最前面の専用NSViewで全項目を表示した。閉じたAlternateの文字幅は40.5 ptで一致し、欄の差は16,960画素中494画素だった。無効欄の16,960画素は一致した。[英語2×の座標と画素計測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/style-bands-aligned-pixels-en2.txt>)

遮られていない画面は、同じ固定Reskiaを含む先行署名済み候補 `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c` を同じ素材・設定で起動して採取した。英語2×の新候補と比較するとDefaultの文字幅は30.5 pt、New Bandは46.5 ptで一致した。画素差は通常一覧20,352画素中2,740画素、コンテキストメニュー21,560画素中4,255画素で、余白の内側では各806画素と1,871画素だった。コンテキストメニューの外周の色は先行画面が `#6e6e6e`、新候補が `#a0a0a0` だった。[先行候補の画面と操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/style-bands-reference-unoccluded/>) · [遮られていない画面の比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/style-bands-pixels-reference-clean.txt>)

試作 `def53a02…` の日本語メニュー幅は114 pt、Bandlessでは105 ptだった。修正候補では全角11 ptを見込んでメニューを広げ、日本語900 pt・1×／2×の旧候補と同じ127 pt、Bandlessでは116 ptに揃えた。行の高さ・クリック位置と診断用の描画を確認し、英語の幅と欄・通常一覧も修正候補で再試験した。[日本語1×の計測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/style-bands-aligned-pixels-ja1.txt>) · [日本語2×の計測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/style-bands-aligned-pixels-ja2.txt>)

`--snapshot-style-bands` と `--snapshot-delay-ms 12500` で開いている一覧を直接PNGに書き出した。英語2×の通常一覧は424×48画素で、画面と診断PNGの差が出た70画素のRGB差の最大値は1だった。PNGのSHA-256は `28378cec0bbb5c6972281de045214f60c47359b721f389cb81bca8b64f1742fd`。日本語2×のコンテキストメニューは254×110画素で、186画素のRGB差の最大値は1だった。PNGのSHA-256は `9eed8552e0576e6d778b12b0927d65d9bf992d875c0fce13580d255f7d83969a`。

製品経路の描画ログとAXで通常一覧とコンテキストメニューがAppKitに載ることを確認した。`ClassicComboPaint.cpp` と `ClassicChoicePopup_mac.mm` のコンパイル依存にはJUCEのヘッダーが現れなかった。文書の座標とイベントを渡すホスト、周囲の部品とStyleの別のコンテキストメニューは後続の対象に残る。[英語の診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/style-bands-aligned-en2/diagnostic.png>) · [日本語の診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/style-bands-aligned-ja2/diagnostic.png>) · [描画ターゲットのコンパイル依存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/style-bands-aligned/control-deps.txt>)

## 初回作成失敗と倍率変更

英語1280 pt・1×で `PRODUCER_APPKIT_WINDOWS` を外し、`PRODUCER_COMBO_SURFACE_FAILURE` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE` を `initial` にした。欄、一覧とコンテキストメニューの初回作成失敗をログで確認した。独立AppKitパネルは状態表示を経てReskiaで再描画し、Esc、既定の変更、保存・別起動を照合した。[通常一覧の初回状態](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/style-bands-aligned-initial/selected-initial-02.png>) · [コンテキストメニューの初回状態](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/style-bands-aligned-initial/context-toolbar-initial-02.png>) · [復旧のログと操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/style-bands-aligned-initial/>)

両変数を `resize` にし、一覧とコンテキストメニューをそれぞれ開いたまま同じ画面を2×→1×→2×に切り替えた。Reskia面の作成失敗時は前のフレームを保持した。2×に復旧した一覧20,352画素、コンテキストメニュー21,560画素はそれぞれ往復前と一致した。続けて取消し、既定の変更、履歴、保存・別起動を確認した。倍率の異なる物理ディスプレイ間の移動は、統合候補でメニューを開いた状態と閉じた状態を再試験する。[倍率往復の画像とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/style-bands-aligned-resize/>)

## 実機Core Audioと範囲WAV

Defaultを既定にした保存STPを別の作業コピーから通常起動した。診断dylibを外し、Style Designerのaccordionをダブルクリックし、Play From StartでMotifを試聴した。MacBook Pro内蔵スピーカーの48 kHz Core Audioで、旧・新ともサンプルフレーム61,393、非無音64,302、ピーク0.02420076169、自然終了とピーク0への復帰を確認した。期限超過、外部コールバックの欠落、ルーティングの欠落は0件だった。音響録音・聴取は統合試験に引き継ぐ。[旧候補の実機結果](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/style-bands-core-old-verified/settled.json>) · [新候補の実機結果](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/style-bands-core-aligned-verified/settled.json>)

先行S4の外部Style Trackと内蔵Patternを各候補で0〜6,144 tick書き出した。4本とも48 kHz・ステレオの192,000 framesで、旧・新と先行WAVがケースごとに全バイト一致した。外部StyleのSHA-256は `21a94216256a156275d5ced48c3c4959327af71bff68b49523d2967b264cacdc`、内蔵Patternは `bf04ac8c0e183243478bdfdecaa0195b90b5d3b1bcc0c35bd82300534847aceb`。実行前後で入力ファイルのハッシュが一致した。[S4のWAV、ログとハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/style-bands-fixed-wav/>)

## 次のPattern／Motif文書

候補 `1d122e8a…` で同じProjectの `Heartland Study.stp` を開き、Style DesignerのPattern Aをダブルクリックした。別プロセスではaccordionを開き、Expand Pattern PartでMotif側の欄を表示した。英語1280 pt・2×でPattern property pageは両入口でPiano Rollを表示し、22 ptの選択行が欄と重なった。欄と一覧はPattern Aで `236,138,120,24` ptと `236,26,120,136` pt、Motifで `236,697,120,24` ptと `236,585,120,136` ptだった。MotifのAX一覧にはMotif Bandが加わった。EscでPiano Rollを保持して欄にフォーカスが戻り、素材のハッシュが一致した。次はPatternを選び、名前入力・取消し・保存と別起動を比較する。内蔵Pattern TrackではTrack Group AssignmentとFlagsの追加候補を調べる。[Pattern Aとaccordionの欄・旧一覧・AX](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/style-pattern-page-baseline/>)
