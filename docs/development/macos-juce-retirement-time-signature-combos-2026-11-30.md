# 拍子設定のBeatとDivide Beat into

2026-11-30。Segmentの `Change Time Signature` と、内蔵Pattern Trackの `Set Part Time Signature and Grid` が共有する2欄を移行する。Beatの数字はReskiaで組版し、分割欄と一覧は分母・分割数に応じて既存の音符／連符SVGを固定Reskiaへ渡す。10以上の分割は数字で表示する。SegmentではAppKitの入力欄を既存の確定と範囲検証へ接続し、Patternでは候補を選ぶ。C++の描画ターゲット `producer_sequence_raster` の `BeatDivisionPaint.cpp` がこの描画を担う。JUCEは現在のダイアログの入力・値・履歴への接続に使う。親の枠やスピン、Propertiesの拍子ボタンなどは台帳の別の状態として管理する。[拍子ダイアログ](../../apps/desktop/src/editors/SegmentCreation.cpp#L654) · [音符・連符の描画](../../apps/desktop/src/appearance/BeatDivisionPaint.cpp)

## 比較基準

旧候補の展開済みarm64実行ファイルは `3909b5dc8de45e59af9ddb4f347d8cb41b36033188232ac147a761d8c2d6e3af`。`Meter Study.pro`（`a83197e19ee6e24f0d6966f7c4743a60837ef023e40ea255338e27a3fec41831`）から `Meter Groups.sgp`（`7b0c9f2556a810a69b7495e5c4084393f75789740060538936238b95e390df32`）を開く。各試行では別の作業コピーを使う。先行の通常操作と取消しはPChannelの記録にある。[旧欄の初回採取](macos-juce-retirement-sequence-pchannel-2026-11-30.md#次の作業)

英語1280 pt・2×で第2グループのTimeSigイベントを選び、F11のPropertiesから拍子ボタンを押した。Beat 8と分割2を開き、Escで欄の値を保持した。分割3を選んで連符を表示し、Beat 4の候補を確定した。分割欄に0を入力するとOKが無効、11で有効になった。親のCancelで変更を取り消し、再表示で8と2を確認した。次にBeat 8を保持して11を確定し、Undoで入力と全バイト一致、Redoと別起動で変更後と全バイト一致した。

保存した旧候補の `Meter Groups.sgp` は `7b6780556cabc939303591e3ba8618e63fb2a4847a3a2c1fbf7a3af5073fc876`。独立RIFF照合で第2グループの9216 tickにある5/8の分割だけが2から11へ変わった。他グループ、同じトラックの先頭イベント、Project内の他のファイルは入力と一致した。

コンパイル依存とシンボルの証拠は、外部作業ルート `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/` の `time-signature-division-deps.txt` と `time-signature-division-symbols.txt`。この描画ファイルのコンパイル依存にJUCEヘッダーは出ていない。旧候補の操作と画像は `time-signature-combos-en2-reference-checked/`、操作スクリプトは `time-signature-combos.py`。

## 試験用Release

| 対象 | SHA-256 |
| --- | --- |
| 新候補の展開済みarm64実行ファイル | `be8eb1dec237f18a463fffc967c81eb27ffe1078565d8604939c2d922235785f` |
| アドホック署名済みZIP | `bc2824b98d320aa51ca2c6ba046ca07b1c221e4128c43dcccf2d832ef1aca4da` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

標準macOS Releaseで全160 CTest、Reskiaなしの比較構成で全159 CTestが成功した。ZIPを空の場所へ展開し、arm64と `codesign --verify --deep --strict` を確認した。画面試験は `--open`、`--ui-settings`、`--monitor-probe` で別の作業コピーを開き、`PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を1にした。両候補は同じ診断設定でCore Audio機器の列挙を省いた。

試行候補 `ab7362bc…` では、Segmentで数値を手入力してReturnを押した直後に新しい欄の青い選択色が残った。旧候補の白地に揃え、編集可能なPChannel欄も同じフォーカス表示にした。英語2×の入力確定後の分割欄で、旧候補とのRGB差は5,184画素中2,584画素から84画素に減り、新候補の残りは数値の輪郭内に収まった。調整の前後で保存した `Meter Groups.sgp` は旧候補と全バイト一致した。

## 通常操作と画素比較

英語1280 pt、日本語900 ptを各1×／2×で操作した。欄と一覧の矩形、矢印と候補行へのクリック、ダイアログの上に重なる順序、Escの後の値を照合した。Beat欄は54×18 pt、一覧は54×68 ptで6行。分割欄は54×24 pt、一覧は54×142 ptで7行を表示し、初期選択の2から表示を始めた。英語2×の閉じた欄で、Beatの数字8の幅4.5 ptと分割2の音符の輪郭幅8 ptは旧候補と一致した。Segmentの4条件で、分母の変更と取消し、分割11の確定、Undo／Redo、保存・別プロセス復元を比較した。新候補が保存したSGPは旧候補と全バイト一致した。

| 表示条件 | Beat欄 | Beat一覧 | 分割欄の音符 | 分割一覧 | 数値入力の確定後 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 日英2× | 94 / 3,888 | 1,491 / 14,688 | 92 / 5,184 | 698 / 30,672 | 84 / 5,184 |
| 日英1× | 40 / 972 | 459 / 3,672 | 36 / 1,296 | 235 / 7,668 | 53 / 1,296 |

値は、同位置の画面PNGでRGBが変わった画素数と領域の全画素数。実行別の画面PNG、AX、枠座標、Projectハッシュは `time-signature-combos-*-calibrated-normal/`、全範囲の計測は `time-signature-calibrated-pixels.txt` にある。`time-signature-combos-calibrated/` にビルド・署名・展開済み実行ファイルとCTestを保存した。

日本語900 pt・2×では、Kotoeriの候補窓と AppKitの `AXTextField Divide Beat into` を採取した。候補を確定しても親の分割値2を保持し、文字欄で日本語を確定するとOKが無効になった。親のCancel後は入力の全ファイルを保持し、試験前の入力ソースに戻した。候補窓はmacOS所有で、画像とAXは `time-signature-combos-calibrated-ime-confirmed/` にある。

内蔵Pattern Trackは `Project2.pro`（`7cce85469055fe1a36c6d233a3cf18a63a8b43845b84a0f2981f06f23ebdb64f`）の `Segment1.sgp`（`2e4874ca51ffd66eda1c831e20cdb235e5f023979c7f6a5c62d77d211e39bb43`）からPatternタブを開いた。4/4・4分割で分割欄の文字側を押すと候補一覧が開き、Escで閉じた。Beat 8をクリック、分割3をHome／矢印／Returnで選択した。親のOK、Undo／Redo、保存・別起動で4/8・3分割を確認した。旧候補と新候補の保存SGPは `9ce8a88f935709ae3c088c2aaecba47e8b59f904e06a897f14f9e565dd3c880f`。RIFFで内蔵Patternの `ptnh` の分母と分割数の変更だけを確認した。`pattern-meter-combos-reference-accepted/` と `pattern-meter-combos-calibrated/` に画面と操作を採取した。[比較素材の来歴](ui-fidelity-uif-06-11-2026-11-15.md)

## 失敗・復旧と共用経路

両欄と一覧でサーフェス作成を強制的に失敗させた。初回失敗では独立窓の欄と一覧でAppKitの `!` を採取し、再描画後に一覧を確定した。`time-signature-combos-calibrated-initial-screen/` の `initial-faces-01.png`、`initial-list-02.png` と `initial-list-04.png` が状態表示と復旧の証拠。別の実行では一覧を開いたまま同じディスプレイで2×→1×へ変更し、ログに前フレームの保持が出た後で候補を確定した。2×へ戻し、入力・保存・別起動の結果まで通常実行と一致した。`time-signature-combos-en2-calibrated-initial/` と `time-signature-combos-en2-calibrated-resize/` にログ、画像、保存値がある。

共用コンボの値ラベルと編集時のフォーカス表示の変更を受け、PChannelの候補・手入力・保存と、Sequence Part／Snapの選択とノート編集・保存・別起動を同じ候補で再試験した。結果は `time-signature-calibrated-pchannel-checked/` と `time-signature-calibrated-snap-checked/`。独立ダイアログと一覧は画面PNGで採取した。独立窓のアプリ内診断PNG、異なる物理ディスプレイ間の倍率移動、通常起動のCore Audioは後続の統合試験に引き継ぐ。

## 保存後のWAV

両候補でそれぞれ保存した `Meter Groups.sgp` を指定して開き、`--monitor-probe` の演奏対象が `Meter Groups` であることを確認した。0〜15,360 tickの48 kHz／16-bitステレオWAVは各480,000フレーム、絶対値ピーク1,027。両方のSHA-256は `5b64c50307d6701d5736609da7af224449460912a5273dbd11387f3bda8f6bdc` で一致した。`time-signature-combos-wav-exact/` に起動と音声の結果を保存した。

## 次の作業

次の対象はPropertiesが共有するTrack Groupの欄と一覧。候補 `be8eb1de…` の英語1280 pt・2×で `Param Proof.pro`（`5e1823df85497975f85a51761dbbc87e9db2594fa1d7eb47a01dc880f03e9fe4`）の `Velocity Arrangement.sgp`（`474a7a7009da1a41210759ba3c9e5707fc7f949e8ad32d447f3dcdfe7834f8c0`）を開いた。Velocity曲線を選んでF11を押し、`Track Group Assignment` タブへ移った。値1の欄は51×17 ptで、8行各11 ptの一覧は浮動Propertiesの内部に表示された。Endで25〜32を表示し、Escで値1とProjectのハッシュを保持した。`time-signature-next-track-group-baseline/` に閉じた欄、開いた一覧、End、Escの証拠を保存した。次は同じ操作から埋め込み一覧を移し、Sequence・Styleで使う一覧の位置と確定も比較する。
