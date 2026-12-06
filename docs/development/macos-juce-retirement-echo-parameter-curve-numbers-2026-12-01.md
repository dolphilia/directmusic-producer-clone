# Echoカーブの数値入力・スピン・反転

段階2の1bで、Echoカーブ専用フォームの数値欄14個を `PropertyNumberInput` のAppKit入力面へ移した。欄の枠とスピンは `PropertyFrame`、Flip Vertical／Horizontalは `ClassicButtonPaint` から既存の専用Reskiaサーフェスに描く。既存の確定・検証・履歴と反転コマンドを使う。標準構成のJUCEホストでは位置、表示状態、ボタン入力を仲介する。比較構成のJUCEの数値欄と描画は既存経路を使う。[専用フォーム](../../apps/desktop/src/editors/ProducerProperties.cpp) · [AppKitの数値入力と座標](../../apps/desktop/src/appearance/PropertyNumberInput_mac.mm)

数値欄を追加した直後の候補では、クリック判定が入力欄から浮動Properties全体に広がった。Tabで各欄に移動できた一方、カーソル位置と異なる数値欄がクリックを受け取った。イベント座標をウィンドウの基準へ変換し、入力欄の領域と見えている部分との共通範囲でクリックとアクセシビリティの矩形を決めるよう修正した。修正後は開始条件・時刻欄・値の欄をクリックすると、指定したクリック先にフォーカスが移り、数値欄の矩形が旧候補と一致した。[AppKitのイベント座標](https://developer.apple.com/documentation/appkit/nsevent/locationinwindow) · [修正前のクリック結果](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-number-pointer-native-en2.log>) · [修正後のクリック結果](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-number-pointer-bounds-en2.log>)

## 候補と素材

| 対象 | SHA-256 |
|---|---|
| 比較実行ファイル | `e8fa773faf9a14a6211e37b65395d3838a7cd03c1716275dacd2c1e49eaeb56d` |
| 比較ZIP | `59bb0b821dfe74c0729c26ec890d45bd7cb47a283e71c9f437d82a8e9d8251b1` |
| クリック判定を修正した実行ファイル | `3428ed273dedd5be34543f02a0ba1755a43ed9aedf9bc325fa4c73b025436c2d` |
| 同ZIP | `9c118dad22d7a8d07cd9b129b34de8a73fda84d492fb7f60da5c650d2e442ab8` |
| 組版を調整した受入候補のarm64実行ファイル | `50ccef52ddb66612b40af65343d9539b3df06a539d3d5eb47b9db4b22892e317` |
| 受入候補ZIP | `d5f03554f9f34d235aa1f07d2b642ed01c50b69c6e0bdcab61e73c786178fd9b` |
| 固定Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

時計時刻の試験は前回と同じ `Case.pro`（`8c6a27cef1f122f5672b442a81f74af5d1eca099155666d4676ee1b5bcaf583f`）、`SfxAlarm.sgp`（`df142a256145a7e98e9e8d3b6d1608bcabbb0f07cbcb1a5e8c7cd01ba9b1562b`）、`SfxAlarm.wvp`（`2ce761c2898831ae0ec26c5d0b314fe18147c04e9342cfaf7d11e0b4317498cf`）を使う。両候補の別作業コピーで `--open`、`--ui-settings`、`--monitor-probe` を渡し、通常画面試験はTypeの起動条件を引き継いだ。Treeから `SfxAlarm.sgp` を開き、Echo1:WetDryMixを選んでF11を押す。[Typeの起動設定と素材](macos-juce-retirement-echo-parameter-curve-type-2026-12-01.md#候補と素材) · [通常操作の再現手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/compare-echo-number-and-flip.py>)

## 英語1280 pt・2×の数値と反転

候補 `3428ed27…` で、終了時刻をそのまま開始時刻を進めると元の素材の曲線がSegmentの範囲外となるため、旧候補と同じ手順で終了時刻を先に短くした。開始値への入力をEscで取り消し、開始条件をオフにして26.250をReturnで確定、上スピンで26.251にした。開始時刻500 msを確定し、上下反転、左右反転の順で操作した。保存後のWetDryMixの時刻は768〜1446、端点は45.0／73.749、形状2、フラグ0。Feedback、他の章と素材を保ち、比較候補のSGPと全バイト一致した。SHA-256は `ff0b6fb2dfa457ee38f2498655200cef765f2254b2acdb197c232bf9e4e0b325`。Undo／Redoと別起動の値が一致した。[通常操作と独立照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-number-edit-bounds-en2/verification.json>)

TabとShift+Tabで、時刻欄、Type、開始値、Flip Vertical／Horizontal、終了値、開始条件、Curve(s)見出しを移動した。アクセシビリティの編集欄のロールを揃えて比較するとフォーカスの順序が一致した。`--snapshot-echo-curve-frame` の専用描画面は738×334画素、`--snapshot-properties` ではAppKitの入力文字も含む782×416画素を取得した。通常画面と操作を確認した候補で数値の位置と文字幅に差があったため、次の候補で組版を調整する。[Tab操作の証拠](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-number-focus-bounds-en2/>) · [診断PNGと画面](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-number-edit-bounds-en2/>)

## 受入候補の試験

`50ccef52…` は署名済みZIPから空のディレクトリに展開し、arm64とアドホック署名を確認した。標準Releaseの全160 CTestとReskia無効の比較構成の全159 CTestが成功した。AppKit数値入力、枠・スピン、Flipの描画オブジェクトのコンパイル依存と、Reskia描画アーカイブの全未解決シンボルを照合し、JUCE参照0件だった。アプリの移行用ホストは既存のJUCEウィンドウと操作を仲介する。[署名、CTest、依存情報、未解決シンボル](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/echo-parameter-curve-numbers-final/>) · [比較構成CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-echo-number-final-ctest.log>)

| 通常操作 | 初期フォームの差分画素 | 比較記録 |
|---|---:|---|
| 英語1280 pt・1× | 4,236 / 61,623 | [矩形、画像、保存照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-number-edit-final-en1/verification.json>) |
| 英語1280 pt・2× | 14,555 / 246,492 | [矩形、画像、保存照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-number-edit-final-en2/verification.json>) |
| 日本語900 pt・1× | 4,075 / 61,623 | [矩形、画像、保存照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-number-edit-final-ja1/verification.json>) |
| 日本語900 pt・2× | 14,598 / 246,492 | [矩形、画像、保存照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-number-edit-final-ja2/verification.json>) |

4条件で欄の表示・クリック矩形とボタンの重ね順、Esc・スピン、上下／左右反転、Undo／Redo、保存・別起動を照合した。変更したSGPのSHA-256は4条件とも `ff0b6fb2dfa457ee38f2498655200cef765f2254b2acdb197c232bf9e4e0b325`。英語2×でサンプル4欄の数字幅は旧候補に対して各1画素広くなり、字の左端は一致した。通常時の文字の上端は6画素下がった。Flipの文字幅は上下反転が102→104画素、左右反転は130画素だった。TabとShift+Tabの46箇所の順序はロールを揃えた比較で一致した。[英語2×の字形境界](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-number-glyphs-final-en2.txt>) · [Tab往復](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-number-focus-final-en2/>) · [通常画面と2種類の診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-number-edit-final-en2/>)

音楽時刻では、前回の素材を別作業コピーで開き、終了値とGridを確定した。2番目の曲線は603〜1483 tick、78.0／77.0、形状2、フラグ0で一致した。混在選択では両方の時刻欄と両Flipが無効となり、共通の終了値を編集した後も2曲線の時刻と開始条件を維持した。独立読み取りは128〜576 tick、80.0／40.0、形状2、フラグ0と、896〜1800 tick、35.0／65.0、形状2、フラグ1。両試験で素材・変更・Undo・RedoのSGPが旧候補と一致した。[音楽時刻](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-number-music-final-en2/>) · [混在選択](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-number-group-final-en2/>)

## 強制失敗と復旧

`PRODUCER_ECHO_CURVE_FRAME_SURFACE_FAILURE=initial` で初回のAppKit状態表示を撮影した。別起動の `resize` で同じ画面を2×→1×→2×に切り替え、前のReskiaフレームの保持と再描画を確認した。倍率を戻した画像は246,492画素中6,016画素に差があり、最大RGB差は12だった。両方で通常操作を再実行し、取消し・変更・Undo・Redo・別起動の素材ハッシュは通常の英語2×と全段階で一致した。[初回失敗と復旧](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-number-failure-initial/>) · [倍率往復と復旧](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-number-failure-resize/>)

## 音声と共用部品

0〜2248 tickの48 kHzステレオWAVは、入力状態が両候補で `2a235dc21d08c6f10566a94086ef324b41f9e57c4fd53730ddb1723dc712983c`、編集後が `52af92cc0d697cbba17a017642f2d336739a3c37eaca7735b7a6258d9c18b25d` で一致した。変更後のCore Audio実機では両候補とも48 kHz、Wave 70,235 frame、非無音96,475 frame、ピーク0.12115、外部コールバック欠落・締切超過・配送欠落は各0件で自然終了した。コールバック全体のフレーム数には開始・終了待ち時間の差がある。[範囲WAVと実機ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-numbers-audio/report.json>)

共用部品のLoopでInfiniteから有限への切替とRepeatの入力、フォーカスと確定を再試験し、同じAX状態を確認した。日本語のSegment Startではチェック、スピン、Esc、Tab往復、確定、Undo／Redo、別起動を比較した。両候補の `Segment1.sgp` は一致し、開始値は独立RIFF読み取りで6144 tickだった。Projectは文書の保存時刻を記録する `filh` 内のFILETIMEに5バイトの差があり、別起動では候補ごとに保存ハッシュを保持した。[Loopの再試験](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/segment-loop-tests/echo-numbers-final-en-visual/visual/>) · [Segment Startの画面と保存比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/echo-numbers-start-compare.6KWElHsM/>)

この行の受入はEcho専用フォームに限る。物理画面間の移動と音響録音・聴取は正本の統合試験に引き継ぐ。
