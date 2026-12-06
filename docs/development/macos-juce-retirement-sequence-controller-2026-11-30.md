# Sequence ControllerのAdd New CC Track

2026-11-30（日本時間）。段階2・1b。Controllerの欄を `ClassicComboPaint`、133件の候補とスクロールバーを `ClassicChoicePopup` の専用Reskia NSViewで描く。一覧は親ダイアログの下端を越えるため独立AppKitパネルに置く。RPN／NRPNはAppKitのテキスト入力とReskiaの枠を使い、編集中にASCIIの数字5桁までを受け付ける。数値で有効範囲を判定し、既存のコントローラ追加コマンドと文書履歴につなぐ。[ダイアログの実装](../../apps/desktop/src/editors/SegmentCreation.cpp) · [数値入力](../../apps/desktop/src/appearance/ClassicTextInput_mac.mm)

## 候補と入力

| 対象 | SHA-256 |
| --- | --- |
| 先行候補の展開済みarm64実行ファイル | `84f6ef2c2302fa4f52438d76614fb4f96c06e20028e458edd8758fdb1bf43f44` |
| 試験したarm64実行ファイル | `84af6cd89412bc17bbd9bd8e5082500e6672de7849f59096c1a9db251406230d` |
| アドホック署名済みZIP | `c6e2c9e4b45d72a394c08c1f0be6c0ed435447b9e2154091491ee123f9c2180f` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Windows Focus Baseline.pro` | `5af8367449ffdbb4ce9c66e6d34201bb96b19c8886df48c14a734184f3d9092e` |
| 入力の `EditPosition.sgp` | `5e89930a86d29878499001fc5aa84841f235cd88464d9134824db26079d07495` |

ZIPを空の場所へ展開し、`lipo -archs` と `codesign --verify --deep --strict` を確認した。標準macOS Releaseの160件とReskia無効の比較構成の159件のCTestに合格した。画面試験は `--open`、`--ui-settings`、`--monitor-probe` を使い、それぞれ独立した作業コピーを開いた。通常比較では `PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を1にした。画面の比較では診断用dylibで音声機器列挙を省いた。[候補・署名・ビルドの証拠](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/sequence-controller-release/>)

## 通常操作と保存

1. Treeから `EditPosition.sgp` を開き、PChannel 1のCC欄を右クリックして `Add New CC Track...` を選ぶ。初期値 `PBend - create` の一覧を開き、Page DownとEndで末尾へ移動した。末尾に111〜127を表示し、Escで一覧を閉じるとController欄に戻った。
2. RPNの初期値0で `Pitch Bend Range` を表示した。英数字混じりの `12ab345678` をまとめて入力すると `12345` になった。数値欄でReturnとEscを押しても画面と値を保持し、TabでOKへ移動した。Cancel後の素材は入力と全バイト一致した。
3. PBendを確定、保存し、同じ入口で `PBend` に `- create` が付かないことを確認した。RPNで空欄と16384ではOKが無効になった。上矢印は16383を保持し、下矢印で16382になった。130を確定して保存し、UndoでPBendだけの保存物に戻し、Redoと別起動で元の保存値を復元した。

英語1280 pt・2×の旧候補と新候補で、Undo、Redo、別起動後の作業ファイルハッシュが一致した。RPN追加後の `EditPosition.sgp` は `6da61984c60e0918693b395598b180abcc98b2a098aa0374a394c4addf6e9454`。独立したRIFF検査で、0始まりのPChannel 0にPBendとRPN 130（保存値258）が各1件あることを確認した。[旧候補の操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/sequence-controller-rpn-old-en2/>) · [新候補の操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/sequence-controller-rpn-release-en2/>) · [独立RIFF検査](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/sequence-controller-release-qccl.jsonl>)

日本語900 pt・1×と英語1280 pt・1×では候補一覧をキーボードで操作してNRPN 999を保存した。日本語900 pt・1×では全角数字を混ぜた `９９999` からASCIIの999だけが残った。NRPNを追加した旧・新の保存物は全バイト一致し、SHA-256は `228aa517a4342d233d045064d801c0cd22504c2889bef2315f75eef6b2cd2c78`。独立RIFF検査の保存値は1895。日本語900 pt・2×でもRPNの操作、保存、別起動を再試験し、英語2×の結果と一致した。試験は日英表示とUnicode入力を対象とし、日本語IMEの変換キー操作は後続の統合試験に引き継ぐ。[日本語900 pt・1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/sequence-controller-nrpn-release-ja1-complete/>) · [日本語900 pt・2×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/sequence-controller-rpn-release-ja2/>) · [英語1280 pt・1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/sequence-controller-nrpn-release-en1/>)

## 配置と診断PNG

英語1280 pt・2×でController欄は `597,442,244,18` pt、開いた一覧は `597,460,244,206` pt。どちらも旧候補と同じ位置にあり、候補行のクリック領域は幅234 pt、高さ12 pt。一覧は親ダイアログとその背後のTimelineより上に重なる。2行目の文字幅は両候補とも78 ptだった。数値欄の見た目は45×16 ptに置き、AppKitのAX領域は周囲1 ptを含む47×18 ptになった。入力中の130の濃い画素の幅は旧15.5 pt、新17.0 pt。新候補はキャレットとフォーカス枠をAppKitとReskiaで提示する。旧・新の差はController欄が17,568画素中674画素、一覧は初期201,056画素中13,395画素、Page Down後7,887画素、End後8,657画素だった。日本語900 pt・1×の一覧は旧・新とも `407,393,244,206` ptで、50,264画素中6,181画素に差があった。[英語の画素比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/sequence-controller-release-comparison.txt>) · [日本語の画素比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/sequence-controller-ja1-comparison.txt>)

`--snapshot-sequence-controller` は親ダイアログと、開いているときは別の一覧PNGを出力する。専用面の診断PNGは同じ状態の実機撮影と比較し、201,056画素中561画素のRGB差が最大1だった。実行ログで独立AppKitパネルのReskia NSViewを確認した。専用の一覧とテキスト入力のコンパイル依存は3984行にJUCEヘッダーを含まない。親文書とダイアログの共通ラベル・ボタンの棚卸しは段階2の台帳に従う。[診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/sequence-controller-rpn-release-en2/diagnostic-choices.png>) · [コンパイル依存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/sequence-controller-release/control-deps.txt>)

## サーフェス失敗と復旧

初回失敗は `PRODUCER_COMBO_SURFACE_FAILURE=initial` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE=initial` で試験した。この試行は `PRODUCER_APPKIT_WINDOWS` を設定せずに起動した。クリック直後にAppKitが `Choices unavailable` を表示し、その後のReskia再描画で通常の一覧に戻った。復旧後にRPNを確定し、Undo／Redo、保存と別起動を照合した。[初回失敗の表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/sequence-controller-rpn-release-initial/first-initial-02.png>) · [復旧後の操作とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/sequence-controller-rpn-release-initial/>)

同じ環境変数を `resize` にし、一覧を開いたまま同一画面で2×→1×→2×と切り替えた。欄と一覧で前のReskiaフレームを保持したログを確認した。2×復帰後の一覧は201,056画素中452画素でRGB差が最大2だった。復旧後のNRPNは保存値と別起動を照合した。倍率の異なる物理ディスプレイ間の移動は統合試験に引き継ぐ。[倍率往復の画像とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/sequence-controller-nrpn-release-resize/>) · [復旧後の画素比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/sequence-controller-resize-comparison.txt>)

標準Reskia構成ではRPN／NRPNのJUCE TextEditorとダイアログのJUCEデスクトップピアの構築をコンパイルから除外する。候補一覧は同構成で `useNativeList()` を常に設定し、通常・診断・失敗復旧で独立AppKitパネルを使う。数値制限のない既存のAppKit入力は共通の設定を使う。今回の編集はコントローラレーンの宣言だけを変更した。音声の実機試験と配布候補全体の依存監査は正本の統合試験に引き継ぐ。[標準構成と比較構成](../../apps/desktop/src/editors/SegmentCreation.cpp)

## 次のDLS Instrument

同じ候補の英語1280 pt・2×で `S3 Study.pro` → `S3 Collection.dlp` → Instruments → Instrument 1 → Regions → C5 to E5を開いた。Region Wave欄は `289,293,186,21` pt。既存のToneが1件だけ表示される一覧を開き、Escで閉じるとToneを保持した。入力の `S3 Study.pro`（`9ffee4cf…`）と `S3 Collection.dlp`（`c1f75cdb…`）は前後で全バイト一致した。この素材で開閉を再試験し、割当変更には区別できる2つ目のWaveを含む作業コピーを用意する。[Region Waveの旧経路の画像・AX・素材ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-baseline-retry/>)
