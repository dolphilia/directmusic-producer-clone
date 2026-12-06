# DLS InstrumentのRegion Wave

2026-11-30（日本時間）。段階2・1b。DLS InstrumentのRegion Wave欄は `ClassicComboPaint`、選択一覧は `ClassicChoicePopup` で固定版Reskiaの専用NSViewに描く。2件の一覧はAppKitの親窓内で、背後のInstrument上に重ねる。選択は既存の `DLS Region` 編集コマンドに渡し、DLPの履歴と保存を使う。[Region Waveの実装](../../apps/desktop/src/editors/DlsEditor.cpp)

## 候補と素材

| 対象 | SHA-256 |
| --- | --- |
| 旧候補の展開済みarm64実行ファイル | `84af6cd89412bc17bbd9bd8e5082500e6672de7849f59096c1a9db251406230d` |
| 新候補の展開済みarm64実行ファイル | `d1e88135b1bc1e31cedb96224e8d3ef1394a66b882ea071d0c39f983436d0d7d` |
| アドホック署名済みZIP | `006ef76f20b3905b53a86143f2af4e91678c1a70695f103be9dda2e515a24c0c` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `S3 Study.pro` | `9ffee4cff5fbeac5b57e8e60c772f98826a62245b5c5bca040ba017b201b30c3` |
| `Host.sgp` | `b798a033ae77a89b31815e791365bbb8431df757c733ad47bbcda4abd28691bc` |
| 作業素材の `S3 Collection.dlp` | `25be799dba0eb50203ad2b2ca24da9ce8c5460875665f2d7811905d60373aba7` |
| `Tone.wvp` | `8327c19b326379a2b3093bb4243e41c86ff62f9e1bb70ba22bc316618bc14779` |

空の場所にZIPを展開し、arm64と `codesign --verify --deep --strict` を確認した。標準Releaseの全160件と、Reskia無効の比較構成の全159件のCTestに合格した。既存のS3素材に48 kHz、660 Hz、振幅0.4のモノラルPCM `Alternate 660` を追加した。無効表示用にRegionがない `Empty Instrument` を追加し、同じ素材から候補ごとに別々の作業コピーを用意した。[候補とビルド記録](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/dls-region-wave-native/>) · [素材生成とハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/materials/>)

## 英語1280 pt・2×の通常操作と保存

1. Treeで `S3 Collection.dlp` → Instruments → Instrument 1 → Regions → C5 to E5を開いた。Region Wave欄のToneをクリックすると、ToneとAlternate 660が順に出た。Alternate 660にポインタを移してEscを押すと、ToneのままRegion Wave欄へフォーカスが戻った。作業コピー全体のハッシュは入力と一致した。
2. 一覧を開き直しAlternate 660をクリックして保存した。UndoでToneに戻り、再保存したDLPは入力と一致した。Redoと別起動で再びAlternate 660を表示した。旧・新の保存物は全バイト一致し、DLPのSHA-256は `afbdf4c609d0d7c85ea0f7f23355351bc7e82d6f0fc4fd3b6984303e781d7ef4`。独立RIFF読取で対象Regionの `wlnk` のcueが0から1に変わり、2本のWaveのPCMを保持したことを確認した。
3. TreeでEmpty Instrumentを開いた。Region Wave欄は空で無効になり、クリックしても一覧を出さなかった。

`--open`、`--ui-settings`、`--monitor-probe` で起動し、`PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を1にした。画面比較は音声機器列挙を省く診断用dylibを使用した。[旧候補の画像・AX・保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/old-en2/>) · [新候補の画像・AX・保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/native-en2/>) · [独立RIFF検査](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/riff-check.jsonl>)

日本語900 pt・1×で旧・新の同じ操作を照合し、一覧位置、Esc後のフォーカス、無効欄、Undo／Redo・保存と別起動を確認した。旧・新の一覧は4,464画素中827画素に輪郭と外枠の差があり、保存物は全バイト一致した。日本語900 pt・2×でも同じ操作と保存値を再試験した。Region Waveは候補選択だけを受け付ける。[日本語1×の旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/old-ja1-retry/>) · [日本語1×の新候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/native-ja1-retry/>) · [日本語2×の新候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/native-ja2-retry/>)

## 配置・画素と診断PNG

英語1280 pt・2×で欄は両候補とも `289,293,186,21` pt。候補のクリック範囲は幅186 pt、高さ11 ptで、行の上端はToneが315 pt、Alternate 660が326 ptだった。一覧はNote Rangeの上に重なった。Alternate 660の文字幅は両候補とも60.5 pt。旧・新の画素差は通常欄が15,624画素中243画素、Alternate 660表示時が732画素、無効欄が0画素だった。一覧は17,856画素中2,648画素、Alternate 660のホバー時は2,639画素で、文字の輪郭と一覧の縁に差があった。[画素の比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/en2-comparison.txt>)

`--snapshot-dls-region-wave` で開いている一覧の専用Reskia面を採取した。左右の外枠を除いた186×24 ptを実機画像に対応づけ、17,856画素中62画素で最大1のRGB差を確認した。通常操作で `Classic combo menu: dedicated Reskia NSView in owner AppKit window` を記録した。候補の構築と描画は標準構成の `useNativeDisplay()` と `useNativePopup()` を通り、診断は同じ面を保存する。Instrumentの親パネルと隣接する共通部品は後続の台帳で扱う。[診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/native-en2/diagnostic.png>) · [実行ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/native-en2/runtime.log>)

## サーフェス失敗と復旧

`PRODUCER_COMBO_SURFACE_FAILURE=initial` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE=initial` で、英語1280 pt・1×の初回作成失敗を再現した。開いた位置にAppKitが `Choices unavailable` を表示し、Reskiaの一覧が再描画された。復旧後にAlternate 660へ変更して保存し、Undo／Redoと別起動を照合した。[初回失敗の画像](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/native-en1-initial/first-initial-03.png>) · [復旧後の操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/native-en1-initial/>)

同じ環境変数を `resize` にして、一覧を開いたまま同一画面で2×→1×→2×へ切り替えた。欄と一覧は作成失敗時に前のReskiaフレームを保持した。2×復帰後は切替前と17,856画素が一致した。その後も割当変更、履歴、保存と別起動を確認した。倍率の異なる物理ディスプレイ間の移動は統合試験に引き継ぐ。[倍率往復の画像とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/native-en2-resize/>)

## 固定範囲WAVと実機Core Audio

同じProjectの `Host.sgp` を0〜3,072 tickで書き出すと、旧・新とも48 kHz、16-bitステレオ、96,000 framesだった。ToneのWAVは `7a9c6c3c66517cd2a24e077373cb1495e37c65c7f8ad057aae1f7ccf6ba5b8cd`、Alternate 660は `7fd907c500c9fd4c571caab402965f1770b13e5a32071f94cc3ec314fdd5800f`。割当で出力が変わり、同じ割当の出力は旧・新で一致した。[書き出しと集計](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audio/>)

診断用dylibを外し、MacBook Pro内蔵スピーカーの48 kHz Core Audioで入力DLPと保存DLPを開き直した。`--dls-audition-probe` の試聴・停止・再試聴でいずれも58,782 DLS framesを生成し、停止後のピークは0だった。4試行のcallbackは254〜255回。確認範囲はOSの実機callbackで、音響録音と聴取は統合試験に引き継ぐ。[Core Audioの実測JSON](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audio/report.json>)

## 次のDLS Collection

同じ候補の英語1280 pt・2×で、Treeの `S3 Collection.dlp` を展開して内側の `S3 Collection` を開いた。DLS Instrument、DLS Region、DLS Wave、DLS property pageの4欄で旧一覧を実際に開いた。初期状態の一覧の1行目は閉じた欄の上端に重なり、高さは22 ptだった。DLS WaveはToneとAlternate 660、property pageはInstrument、Region、Sample / Loop、Envelope、PCM Editを表示した。各一覧のEsc後に元の欄へフォーカスが戻り、素材のハッシュが一致した。続いてRegion 1を選び、DLS WaveをAlternate 660へ切り替えるとRegionが `Instrument / Wave defaults` に戻った。Sample / LoopのLoop startとLoop lengthは両方0だった。表示操作後の素材ハッシュは入力と一致した。次はこの状態からLoop lengthを変更し、旧候補の保存と別起動を採取する。[4欄の旧配置とフォーカス](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/collection-retry/>) · [RegionとWaveの連動およびSample / Loop](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/collection-selection/>)
