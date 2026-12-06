# AudioPath Designerのバッファ・効果・Sendの候補欄

段階2の1bで、Add BufferのBuffer Type、Insert New EffectのBase on existing effect、Insert Send／Send PropertiesのDestinationを固定ReskiaとAppKitに接続した。欄は `ClassicComboPaint`、一覧は独立NSPanelの `ClassicChoicePopup` で描く。標準Releaseで従来のコンボ描画とリストのJUCE合成を通らず、候補IDを既存のAudioPath編集コマンドへ渡す。入力を管理するダイアログ、名前欄と減衰欄、ボタンや共通外枠はそれぞれの台帳行で追う。[実装](../../apps/desktop/src/editors/AudioPathEditor.cpp) · [台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)

## 候補・素材・起動設定

| 対象 | SHA-256 |
|---|---|
| 旧arm64実行ファイル | `e2929bd12d38185043d542d08aeaaad4b9e89f688e30c631b0426fd53922d094` |
| 旧ZIP | `b6468d658a76691dfd7f521ebc40fafd98968af22ccd3cc659bd2c364919a2a9` |
| 新arm64実行ファイル | `67a125f7f0b47efb55ed1b60217bf48cdffbe7ab9f8a1fac50b4e6dfa57beebd` |
| 新ZIP | `30b5d00aace9d2b11ebdb24491284e92086b05259802646f3e747eed842a323b` |
| 固定Reskia動的ライブラリ | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Path Designer Proof.pro` | `6de47a50683c6e4df35ce08c1a86774601f16caed58f93986b0c677a6adc3f69` |
| `Path Study.aup` | `8f48daa52030adbe46fecdf7e220e1659a89758fbe5452407f015d99ef4874a7` |
| `Send Arrangement.sgp` | `355b7dcdbf74a69bf0445330d39c5f5cd44f27e80147591e88bbd9d613be66e2` |
| `Studio PCM.dlp` | `33ca33ea9e968dc3d4368d418d387afb968df69f5187c0c0631954c35d94a181` |

署名済みZIPを空の場所に展開し、arm64と `codesign --verify --deep --strict` を確認した。標準ReleaseのCTest 160件、Reskia無効の比較構成159件が成功した。描画ターゲットの `ClassicComboPaint.cpp` と `ClassicChoicePopup_mac.mm` のコンパイル依存にJUCEヘッダーはない。試験ごとにProjectを複製し、`--open`、`--ui-settings`、`--monitor-probe` で起動した。画面比較は `PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS` と `PRODUCER_RESKIA_TRACE` を1にし、機器列挙を省く診断用dylibを用いた。[署名・構成・依存・標準CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/audiopath-choice-aligned/>) · [比較構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-audiopath-choice-aligned-ctest.log>)

最初の作業候補 `0eb11711…` では効果一覧のスクロールバーに矢印が出た。旧候補と同じ矢印なしの表示を共用の直接描画から選び、最終候補では同じ7行の位置とクリック領域で候補を実際にスクロールして比較した。[修正前の画面・保存](macos-juce-retirement-pattern-part-form-2026-11-30.md#次のaudiopathの比較基準)

## 画面・入力と保存

`Path Designer Proof.pro` のTreeから `Path Study.aup` を開いた。英語1280 ptと日本語900 pt、1×と2×で次の操作列を比較した。

1. Add BufferでStereo InputからMono Mix-inを選び、Applyで追加した。Undo時のAUPは入力と全バイト一致し、Redoで追加時のバイト列に戻った。
2. Insert EffectではChorusをクリックしても一覧が開いたままだった。ホイールでWavesReverbを表示して確定するとOKが有効になり、保存時のインスタンス名は `WavesReverb1` だった。
3. Insert Sendで `4  Stereo Mix-in` と減衰−450を選んだ。Undo／Redoと別プロセスでの復元後、Effects Listの既存SendをEffect Propertiesから開き、`3  Stereo Mix-in` と−700に変更した。保存して別プロセスで同じ割当を確認した。

新規バッファには作業コピーごとにGUIDが作られた。出現先の属性・記述子の2箇所を独立RIFF読み取りで特定し、GUIDを揃えた後のデータを照合した。8実行で各操作後のAUPが一致した。作成したMono Mix-inのチャンネル数1とMix-inフラグ8、WavesReverbのクラスと名前、Sendの割当GUIDと減衰を個別に確認した。[日本語2×の操作と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-matrix-aligned-ja2/>) · [英語2×の操作と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-matrix-aligned-en2/>) · [交換前の保存値・全候補の独立RIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-riff-matrix.json>)

4組の比較で欄とリストの位置、表示行のAX矩形、マウスで選べる領域が一致した。Buffer TypeとSendの行は20 pt、効果一覧は12 pt。候補名の実測幅は2×のMono Mix-inが62 pt、FileOutputが102 pt、`4  Stereo Mix-in` が79 ptで一致した。閉じた欄のStereo Inputも74 ptで一致した。日本語2×のInsert Sendの閉じた値 `3  Stereo Mix-in` は98 ptから98.5 ptになった。下表は英語2×でRGBが異なる画素数。効果一覧には矢印なしのスクロールバーの輪郭差、各欄・一覧には文字の輪郭差がある。[英語2×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-visual-en2.json>) · [英語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-visual-en1.json>) · [日本語2×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-visual-ja2.json>) · [日本語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-visual-ja1.json>)

| 入口 | 閉じた欄 | 一覧 |
|---|---:|---:|
| Add Buffer | 981／24,640 | 3,909／116,480 |
| Insert Effect | 408／19,380 | 5,819／87,720 |
| Insert Send | 1,222／24,640 | 2,349／71,680 |
| Send Properties | 1,231／24,640 | 2,348／71,680 |

標準ReleaseのTraceとウィンドウの採取で、欄と一覧のReskia／AppKit提示と、一覧が親ダイアログより前にあることを照合した。3一覧のEscで元の欄へ焦点が戻り、親の取消し後の保存は入力と同じだった。Add Bufferの診断PNGは `--snapshot-audiopath-choices` と `--snapshot-delay-ms 11000` で開いた一覧から採取した。560×208画素で実画面と異なる372画素のRGB差は最大1。SHA-256は `0da477a3c724bd34d6e5882ba11317c00f87e86d42fd3f69a14f00205075708a`。[通常経路・AXと診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-diagnostic-aligned/>)

## サーフェス作成の失敗と復旧

英語1280 pt・2×で `PRODUCER_APPKIT_WINDOWS` を外して既定ホストも試した。`PRODUCER_COMBO_SURFACE_FAILURE` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE` をそれぞれ `initial` にし、Add Bufferを開いた直後のAppKit状態表示 `Choices unavailable` と、その後のReskia再描画を採取した。復旧後にMono Mix-inとWavesReverbを追加し、Sendを作成・変更して保存と別起動を確認した。[AppKit状態表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-matrix-aligned-initial-final/add-buffer-initial-01.png>) · [再描画](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-matrix-aligned-initial-final/add-buffer-initial-04.png>) · [強制失敗のログと復旧後の操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-matrix-aligned-initial-final/>)

両変数を `resize` にし、Add Bufferの一覧を開いたまま同じ画面で2×→1×→2×に切り替えた。ログで欄と一覧が前フレームを保持したことを確認し、復旧した2×画像は116,480画素すべてで往復前と一致した。物理ディスプレイ間の移動は統合試験で行う。[倍率往復と復旧](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-matrix-aligned-resize-final/>)

## 保存したAudioPathの再生

旧・新それぞれで編集したAUPを開き、Assign to Primaryで `Send Arrangement.sgp` に組み込んだ。独立RIFF読み取りで組み込んだAudioPathと保存AUPが一致し、SegmentのトラックとProjectの参照先を保持した。Segmentの有効フラグが立つことと、Project保存でSegment参照の時刻・サイズが更新されることを確認した。新しいMono Mix-inのGUIDだけを揃えたSegmentは旧・新で全バイト一致した。[保存したProject・AUP・SGPの全ハッシュとRIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-embedded-riff.json>)

診断用dylibを外し、組み込み保存後の作業コピーと別プロセスでPlay From Startを実行した。MacBook Pro内蔵スピーカーの48 kHz Core Audioで両候補ともDLS 72,000フレーム、ピーク0.07109760493、2秒で自然終了し、終了後のピークは0だった。レンダー期限超過、外部コールバック欠落、ルーティング欠落は0。音響録音と聴取は統合試験に引き継ぐ。[旧候補の実機ログとWAV](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-playback-old/>) · [新候補の実機ログとWAV](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-playback-aligned/>)

別の起動で0〜3,072 tickを48 kHz・16-bitステレオ、96,000 framesのWAVとして出力した。旧・新の全バイトが一致し、SHA-256は `1e1f68469cedb57a57206234183e0ae399fdf6f8258332a6c0d23a9d7118c63f`。どちらも対象ファイルのハッシュを保持した。[新候補の範囲WAV](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-playback-aligned/mix.wav>)

## 割当ダイアログへ展開した後の回帰

次の候補 `722aaaab…` で、親AlertWindowへの候補欄の配置を共用化した。標準Releaseの160 CTest、英語1280 pt・2×の3一覧、フォーカス復帰と取消し、Mono Mix-in・WavesReverb・Sendの編集と保存・別起動を再試験した。Add Bufferの診断PNGは受入候補と全バイト一致した。[通常・診断・取消し](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-shared-alert-regression/>) · [保存と別起動](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-matrix-shared-alert-en2/>) · [変更後のReleaseとCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/audiopath-assignments-start/>)
