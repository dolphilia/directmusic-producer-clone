# 横Sequenceを専用NSViewに提示する試作

2026-11-30。比較基準は展開候補 `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。入力は `Windows Focus Baseline.pro`（`5af8367449ffdbb4ce9c66e6d34201bb96b19c8886df48c14a734184f3d9092e`）と同じProject内の `EditPosition.sgp`（`5e89930a86d29878499001fc5aa84841f235cd88464d9134824db26079d07495`）。作業コピーを各方式に分け、Volume上の同じ比較素材から複製した。[基準と素材一覧](macos-juce-retirement-baseline-2026-11-30.md) · [対象台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md#juce描画退役の依存追跡段階0)

## 表示と編集

最初に画面比較した試作の展開arm64実行ファイルは `e83e8c623e306232dd57751e24e7ee8176a61edb6771bb85187719a19e38bbe6`、アドホック署名したZIPは `01d637cdd509a67b4c07e438b536c2d1e571e693e3b1aeac4f284ae342b2a782`。先行候補のReskia／AppKit設定を共通に使用し、試作に `PRODUCER_NATIVE_SEQUENCE=1` を追加した。Treeで `EditPosition.sgp` を展開し、子項目を選択してReturn。初期の表示は0 tick、倍率0.375、横位置0。英語設定は `application-language=2` とクライアント幅1280 ptを使用。1×と2×は同じ物理ディスプレイの実バッキングで取得した。

| 実機の初期画面 | 先行候補とのRGB差の画素数 | 最大成分差 |
| --- | ---: | ---: |
| 日本語900 pt・2× | 673 / 2,242,800 | 150 |
| 日本語900 pt・1× | 279 / 560,700 | 73 |
| 英語1280 pt・2× | 1,202 / 3,829,760 | 150 |
| 英語1280 pt・1× | 474 / 957,440 | 74 |

日本語900 pt・2×の差はルーラーの数字523画素と鍵盤ラベル150画素に限られ、ピアノロール本体の差は0画素。罫線・鍵盤の境界、青い音符と開閉ボタンの前後・クリップを同じ位置で確認した。文字はLucida GrandeとMenloを登録したSkParagraphで組み、ラベルの割付と描画輪郭を別に照合した。上表は画面全体のRGB差で、AXと編集の照合は下記の操作を使用した。[純粋な描画モデル](../../apps/desktop/src/sequence/SequenceScene.cpp) · [文字組版とラスタ](../../apps/desktop/src/sequence/SequenceRaster.cpp)

日本語900 pt・2×で時刻を7520 tickに置き、白鍵と黒鍵をクリックした。双方で試聴2回、時刻表示3:2:608とカーソル7520 tickを維持。半透明矩形の画素範囲は両候補とも白鍵 `x=1010〜1021, y=458〜467`、黒鍵 `x=1010〜1021, y=480〜489`。クリックで縦に11 pt移り、横の位置と幅は一致した。日本語900 pt・1×でも同じ操作を実行した。

ノート選択、ドラッグ中の画像、Escで戻した画像、ドラッグを確定して保存したSGP、Undoをそれぞれ採取した。確定SGPは両候補で `9c839bff6406e8508cca74c0d2b77df0dbf5bbe0e13d17ea000663bb39706387`。全ノートを選択して削除、Undoと保存で入力のSHA-256、Redoと保存で `2f0937e9e4d6f6d4264bf36f45c96de3b845e35a0fe873d6973d91ac390a3351` に一致した。別プロセスで編集済みProjectをTreeから開き、編集済みSGPを復元した。ズームは0.375→0.46875。右スクロールで左端が838→1964 tick。鍵盤側のスクロール操作も両方式の画像に記録した。試聴後と再生時のCore Audio診断のレンダー期限超過・外部コールバック欠落は各0件。実音の録音・聴取は後続。

別のオフライン試験で、先行候補 `816576df…` と後続候補 `f82f5f02…` の `EditPosition.sgp` から、0〜6144 tickを48 kHz・16 bit・2チャンネルで書き出した。192,000フレーム、ピーク1062で、SHA-256 `0b2f1ccb571ab53c779ee9dbc5fb98afb35d521bce854b3456aeed2b92b723ca` が一致した。証拠は `sequence-fixed-range/{base,candidate}/`。

## 表示・診断・障害を区別した証拠

ピアノロール、鍵盤、ルーラーの矩形と文字、選択、位置線は独立ターゲットから直接Reskiaへ描く。既存Canvasがヒット判定と編集・履歴を提供し、移行用ホストが論理座標を変換する。コンパイルコマンド、ヘッダー依存、未stripのライブラリシンボル、CTestの実行ファイルの動的依存を採取した。描画ターゲットと試験はJUCEのヘッダー・リンクを使わない。Reskia有効Releaseの全160 CTest、旧構成の全159 CTestが成功した。[テスト](../../tests/unit/sequence_raster_tests.cpp) · [ホストの境界](../../apps/desktop/src/editors/Timeline.cpp)

`--snapshot-native-sequence <絶対パス> --snapshot-delay-ms 4200` で通常提示と同じReskiaピクセルをImageIOでPNGへ出力した。日本語900 pt・2×の1394×890 pxの診断は、画面上のクライアント左185 pt・上139 ptと対応する。アルファ255の597,992画素を画面と比較し、RGB差は最大2。周辺の旧Canvas部品の場所は透明。ウィンドウ全体の `--snapshot` へ専用面を合成する対応は後続で、今回の直接描画証拠には専用PNGを用いる。再生中の位置線はAppKit側で幅2〜4 pt程度のdirty rectが連続し、幅3 ptの更新例で描画0.09〜0.16 ms、提示0.01〜0.02 ms。入力イベントから可視更新までの横縦同条件のp95は段階3に引き継ぐ。

- **通常表示・部分更新**。メイン窓と子窓の旧peerからは試作の領域を除外し、専用NSViewにReskiaのサーフェスを提示する。子文書の前後やピアノロール以外の操作と図形は移行用ホスト。
- **初回失敗**。`PRODUCER_SEQUENCE_SURFACE_FAILURE=initial` で初回を失敗させた。画面とログにAppKitの状態表示、次の更新にReskiaの復帰を記録した。復帰後の鍵盤、Esc、編集、Undo／Redo、保存値は通常試験と一致した。
- **リサイズ失敗**。`PRODUCER_SEQUENCE_SURFACE_FAILURE=resize` で境界を967 pt前後まで広げた際に失敗を強制した。元のルーラー・ピアノロールと位置線を保持し、新しく広がった範囲はグレーだった。再作成後に全幅へ再描画し、編集・保存・Undo／Redoで同じSGPを得た。

## 旧ラスタの範囲を削った候補

次のarm64候補 `8bd4aa79115b0c2a78e92c7a0bad159571da9724041af0b98c773f07d1a54902`、ZIP `bb2ef38f4f033b31a623c54c9ab32f3ec8f024128de9c5b576346805d1479286` で、専用面の位置線に対する旧背景採取・JUCE画像合成を除いた。旧位置線の採取前に専用面を矩形リストから引き、対象外のTiming、CC、空白の区間だけを旧ホストで描く。旧鍵盤とルーラー文字のコールバックは専用ビューが接続している間は呼ばず、旧Sequenceの処理は隣接のCCと展開ボタン下の領域を描く。試作有効の横表示を対象とする。従来構成の比較用コード、曲線、他トラック、Pattern子ビュー、子窓peerとウィンドウ全体の診断は引き継ぐ。Releaseの全160 CTestが成功した。影響する再試験は横ルーラー、Sequenceの展開・選択、位置線を共有するTiming・CCと空白、初回・リサイズ失敗、専用PNG。

同候補で英語1280 ptの1×／2×、日本語900 pt・1×と日本語2×のリサイズ失敗を再実行した。日本語・1×の部分更新44回は幅2〜4 pt、縦445 ptで、Reskia描画p95 0.165 ms、AppKit提示p95 0.014 ms。日本語2×のリサイズ試行は前フレームを保持し、回復後の編集・Undo／Redo・保存まで一致した。

共用NSViewを開始時刻欄にも接続した候補 `ae02604b…` で、英語1280 ptの横Sequenceを同じプロセスで開いたまま、同じ物理ディスプレイを2×→1×→2×と切り替えた。切替後にポインターやキーの入力をせず、固定Reskiaの再描画ログで2.00、1.00、2.00を、実機画像で鍵盤とルーラーの表示を確認した。証拠は `latest-sequence-scale-with-properties/` の `runtime.log`、`edit-position.png`、`scaled-1x.png`、`scaled-2x.png`。異なる物理ディスプレイ間の移動と他の代表面の倍率往復は後続。[共用NSViewを更新した候補](macos-juce-retirement-segment-start-2026-11-30.md)

進捗の中央揃えと警告用の折返し・太字・SVGを共用ラスタへ追加した後、候補 `37acead1…` で日本語900 pt・英語1280 ptを各1×／2×で再試験した。全4条件でTreeからEditPositionを開き、専用PNGを再採取した。日本語900 ptでは各倍率で編集と保存、48 kHzの実機診断も再実行した。証拠は `post-warning-sequence-{ja,en}-{1x,2x}/`。別起動での復元とサーフェスの強制失敗・復旧は上記の候補に対応する。[後続候補のハッシュ](macos-juce-retirement-tree-input-2026-11-30.md)

## Reskia Releaseの既定経路と全窓PNG

旧Sequence描画の選択メニュー、`PRODUCER_NATIVE_SEQUENCE`、`--snapshot-reskia`、旧ラスタに戻る処理を削除した。Reskia Releaseでは専用NSViewへ直接提示し、展開済みのピアノロール・鍵盤・音符・半透明矩形の描画をReskia側に揃えた。Part開閉ボタンの罫線・押下・フォーカス・絵柄も同じビューで描き、旧処理がその下を描くための切り欠きを除いた。入力、AXのボタン操作と名称、Partの展開状態は移行用ホストから同じコマンドを呼ぶ。Reskiaをリンクしない互換ビルド、隣接するトラックや子窓の提示、旧位置線がサンプリングする他の面は台帳へ引き継ぐ。[直接描画](../../apps/desktop/src/sequence/SequenceScene.cpp) · [旧経路の範囲](../../apps/desktop/src/editors/Timeline.cpp)

候補 `47ed90e0d478d8e9d1b59b31bf824787ac7a12c3e05530715069a9ea85b19183` をアドホック署名済みarm64 ZIP `4d6d2b8378b870cd78837223cf4e33bca7055ebd680f007b69cedbf21228f698` から空の場所へ展開し、署名と全160 CTestを確認した。AppKit窓を使用し、旧切替を設定せずに、同じ物理ディスプレイで日英2条件を各1×／2×で開いた。通常画面、同じピクセルから作る専用PNGと、AppKitのコンテンツ階層を採取する全窓 `--snapshot` を照合した。全窓PNGは1×で900×595、1280×720 px、2×で1800×1190、2560×1440 px。タイトル帯を除いて位置を揃えると、Tree・ルーラー・鍵盤・音符・下側の比較領域は全条件で不透明、RGB差は各成分最大2だった。日本語900 pt・2×の全窓PNGは `901e0ff19c1a255a347a50b27c4e196050b0977c00e313558db8771e3d9b8157`、専用PNGは `300bf551e6b7ae355c245d1f7f2e089a4d2ac032d892f4dfd7661a3ba511c691`。初期の全窓PNGで重なった背景が消える問題は、AppKitへの採取中に各専用ビューの透過領域を消去せず、下の表示を保持するよう修正した。[全窓のAppKit採取](../../apps/desktop/src/appearance/AppKitWindow_mac.mm)

日本語900 ptで開閉ボタンを押したまま撮影し、ボタン解放で閉じ、もう一度開いた。AXの開閉名と表示が連動し、Part開閉ボタンの部分更新は17×16 ptだった。初回・リサイズ失敗を別実行で強制し、初回はAppKitの状態表示、リサイズは直前のReskiaフレームを保持した。復旧後に白鍵・黒鍵、ドラッグとEsc、保存・Undo／Redoまで行い、移動SGP `9c839bff…` と編集SGP `2f0937e9…` は最初の候補の保存値と同じだった。この追試ではMacの音声デバイスを切り離した。実機Core Audioと音響録音、異なる物理ディスプレイ間の移動は再試験する。[診断条件](macos-juce-retirement-warnings-2026-11-30.md#単一ボタンの提示の追試)

追試の証拠は `sequence-standard-direct/`、`sequence-default-{ja,en}-{1x,2x}/`、`sequence-default-recovery-{initial,resize}/`。全窓比較は各条件の `window-pixels.txt`、開閉とサーフェス失敗は `runtime.log`・`disclosure-pressed.png`・`initial-surface-failure.png`・`resizing-surface-failure.png`・`resized-and-recovered.png` に対応する。

証拠の基点は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/`。展開先は `sequence-candidate/fresh/`、`sequence-legacy-slices/fresh/`。候補ごとの `signature.txt`、`sha256.txt`、`build.log`、`ctest.log`、ヘッダー・リンク記録を保持する。操作は `sequence-tree-verified.zsh`、実機1×切替と復帰は `one-scale.py`。最初の候補は `tree-base-*`、`tree-native-*`、`tree-force-*`、旧ラスタを削った候補は `legacy-slices-*`。各回に作業コピーのハッシュと `runtime.log`、通常・診断・障害のPNG、AXとモニターJSONを保存した。
