# Settings・ToolGraph・Project Treeのスクロールバー

2026-11-30。SettingsのKeyboard Shortcuts、ToolGraphの割当表、Project Treeのビューポートに共用のReskiaスクロールバー描画を接続した。矢印は既存のSVG、レールは市松模様、つまみと押下は勾配と縁、フォーカスは枠として直接Reskiaへ渡す。表・TreeのJUCEスクロールバーから入力側の範囲、矢印の位置、ホバー・押下、フォーカスを取得する。対象ビューの `ProducerLook` では旧ボタン・レールの描画を呼ばず、AppKitの専用NSViewから提示する。Timelineの `ProducerScrollBar`、未接続のビューポートと、入力・AXを担うJUCEホストは台帳に残る。[Reskiaの描画](../../apps/desktop/src/appearance/ScrollbarPaint.cpp) · [入力と表示の接続](../../apps/desktop/src/appearance/NativeScrollbar.cpp)

## 候補と素材

直前の両表の受入候補は `624e7ec04a23b1b8d364285384acad7782386e6f55aa0f45a6a64b83df95886f`。スクロールバーの試作は `50df932e5e7ecb5a178fdded6b22f427f367775900635b111ae28a6648ebbc4b`。初回失敗時の表示を狭い枠に収めた検証候補の展開arm64は `ab8747ef2cfacd1a6f750d6ef13cf78de8027f8181de96d0d98cfe91aa90466c`、アドホック署名ZIPは `b4bd22c223964615dbe98f9585e828696ba6eb4f36c2dcad7f544862607f45f0`。固定Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。空の場所へ展開してarm64、`codesign --verify --deep --strict`、全160 CTestを照合した。従来構成のReleaseは159 CTestに成功した。`ScrollbarPaint` のコンパイル依存と未stripオブジェクトにJUCE参照はなかった。

| 作業コピーの素材 | SHA-256 |
| --- | --- |
| Settingsを開いた `Start Length Proof.pro` | `1e606e0a1fc0083d823e0f39a9f1445b55add266bcb95c15b819166847c44204` |
| ToolGraphの10列 `Velocity Order.tgp` | `720e65f8bbedd74942158503b6af002bb36401d1d21ee5183e379f06e4239d6e` |
| Treeの `S3 Study.pro` | `ad15c812c865508475014791d3106c0fd9d23d7933a2282d6b71507d8a80f3c3` |
| Treeを縦横に伸ばした `S3 Collection.dlp` | `10ed429190df0ed2f7027cdaae05094f6adf71da14adefdec08d4d73919f78ce` |

候補ごとに同じ素材を別の場所へ複製した。すべて2×。Settingsは日英、ToolGraphは英語1280 pt、Treeは英語900 pt・Tree幅150 pt。`PRODUCER_APPKIT_WINDOWS=1`、`PRODUCER_APPKIT_RESKIA_FRAME=1`、`PRODUCER_RESKIA_CONTROLS=1`、`PRODUCER_RESKIA_EDITORS=1`、`PRODUCER_RESKIA_TRACE=1`。機器列挙が応答しないため作業コピーの起動に `external-audio-diagnostic/no-hardware.dylib` を適用した。素材一式・設定・候補のハッシュは各試行と候補ディレクトリに保存した。[スクロールバーの比較起点](macos-juce-retirement-shortcut-toolgraph-cells-2026-11-30.md#スクロールバーの比較起点) · [Tree素材の作り方](macos-reskia-warning-reference-integration-2026-11-29.md#project-treeの縦横スクロール)

## 通常表示と操作

- **Settings。** Command＋コンマからKeyboard Shortcutsを開き、上下左右の矢印、ホバー・長押し・解放、縦横のつまみのドラッグ、行選択のキー入力と縦ホイール、Generalへの切替と再表示を比較した。英語の縦8,512画素、横24,384画素の領域は、通常・それぞれの矢印の押下・つまみドラッグ中の3状態で全画素一致した。復旧後の全窓PNGは英語 `7d266132100c7ad7b43880392b2c52a961f7279d0b283962785bb93a44b503c1`、日本語 `7537007f10793c50ed29546dd229b0a34ff489ab948fe4b64e2b223a33d7c16a`。Projectの入力ハッシュを保持した。
- **ToolGraph。** 通常のTreeから `Velocity Order.tgp` を開き、横つまみを右へドラッグして10列目を表示した。All PChannelsをOff→Onへ移し、左へ戻して1列目のOnを確認した。横44,400画素の比較域で初期・右端・Off直後の画素が一致した。作業コピーのTGPは操作の前後で一致した。`--snapshot` の診断PNGと10列目のAXを採取した。[割当編集と別プロセスの先行試験](macos-juce-retirement-shortcut-toolgraph-cells-2026-11-30.md#toolgraphの割当と保存)
- **Project Tree。** Treeから `S3 Collection.dlp` → Conditional Collection → Instrumentsを右矢印で展開した。横つまみ、縦ホイール、上端・左端の順で、同じ行のAX位置が両候補で `(49,583)` → `(-344,583)` → `(-344,373)` → `(49,583)` と変化した。縦29,632画素と横7,260画素の比較域は、両バー・横移動・縦移動・復帰で全画素一致した。左右のクリップとProjectの全ハッシュの保持を確認した。併せて、スクロールバーが表示されるドック済みTreeをAppKitの全窓PNGに含めるようにした。

## 初回作成失敗と復旧

`PRODUCER_SCROLLBAR_SURFACE_FAILURE=initial` を指定すると、SettingsとTreeは2面、ToolGraphは水平1面で `Classic scrollbar surface creation failed (initial), AppKit status` を記録した。試作では長い状態文字が縦の細い枠を越えたため、メッセージが収まらないサーフェスでは中央の `!` を枠内に提示するようにした。検証候補のSettingsの状態表示画像は `4e36e57c361be66aef6f0a3796a042ee5925854ee7a2d85b3b97ed6de20c1cc2`。再作成後に3画面で縦横の採取手順を再実行した。共有する状態表示の変更に対し、`EditPosition.sgp` の専用Sequence面でも初回のAppKit状態表示と復旧、Partの折りたたみ／再展開、診断PNGを確認した。[状態表示とクリップ](../../apps/desktop/src/sequence/SequenceView_mac.mm)

証拠のルートは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/`。候補・署名・CTestは `classic-scrollbar-status-clip/`、単独描画オブジェクトの依存とシンボルは `classic-scrollbar-appkit/scrollbar-paint-*.txt`。再現操作と画像・AXは `settings-header-tests/scrollbar-accept.zsh` と `scrollbar-{drag-baseline-en,status-final-en,status-final-ja}/`、`tree-scrollbar-tests/compare.zsh` と `{baseline,native,final-failure}-tree-scroll-direct/edit/`、`document-info-tests/toolgraph-cells-accept.zsh` と `combined-en-toolgraph-scrollbar-status-final/wide/`。従来構成のCTestは `table-heading-tests/scrollbar-compat-ctest.log`。

## 次の操作

同じ候補で `Windows Focus Baseline.pro` のTreeから `EditPosition.sgp` を開き、横Timelineの右矢印と左矢印を長押しした。可視左端のtickは `0` → `20416` → `4928`、編集カーソルは0を維持した。`timeline-custom-scrollbar-baseline/` に画像・AX・診断と設定、`sequence-scrollbar-baseline.zsh` に操作を記録した。次はTimelineの `ProducerScrollBar` に共用の直接描画を接続し、横のページクリック・長押し、鍵盤脇と縦Timelineのフォーカス枠・キー入力・ドラッグを確認する。その後、Helpや専用エディターのバー、コンボと階層メニューへ進む。
