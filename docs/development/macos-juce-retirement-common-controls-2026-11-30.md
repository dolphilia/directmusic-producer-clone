# 共通の一覧行と設定の表見出し

2026-11-30。比較基準は段階0の展開候補 `816576df…`。新規ファイルとトラック追加は `Start Length Proof.pro`（SHA-256 `1e606e0a1fc0083d823e0f39a9f1445b55add266bcb95c15b819166847c44204`）の別コピーから、英語900 pt・Retina 2×で操作した。共通の一覧枠・スクロールバーと入力・フォーカスは既存ホスト。行の色・文字・クリップを固定Reskiaと専用NSViewに移した。[開始時刻の素材と起動設定](macos-juce-retirement-segment-start-2026-11-30.md) · [先行候補の比較](macos-reskia-dialog-choices-2026-11-29.md)

| 試験 | 展開arm64実行ファイル SHA-256 | ZIP SHA-256 |
| --- | --- | --- |
| 新規ファイル・トラック追加の共通行 | `7c9807ea886fb1f7f56037f12340524036f885cddbead9b9bd3a85ec4dff03aa` | `5c3aa27cde560ee8f0f8afd3e47930201fdb816c9b1edfaf0a92ef46b25c380c` |
| PChannelの開閉時の提示を固定 | `e9f5d51415180569617f7c01821de61d1e8afe2cbf4225d98ba48d016f3c59c8` | `7e1ea29e434adf94227ff92b2fdf76c6b0a4ab970cf12250d4e724858c4c8b4e` |
| 設定の「キーボードショートカット」の見出しを追加 | `650d126b955b5731838ccb09daccff4d2a47c3318067c00ec8c89f7f3bf4765b` | `ff3edf2c9823385cdcb4b9f9e41659d50a4b0bf37932be3e45c5fd004b63fb26` |

すべて空の場所へ展開して `codesign --verify --deep --strict` とarm64を確認した試作。 `PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS` を両方式で1とした。試作には一覧なら `PRODUCER_NATIVE_CHOICE_LISTS=1`、設定の見出しなら `PRODUCER_NATIVE_SETTINGS_HEADER=1` を追加した。

- **新規ファイル**。Command＋Nで開き、Project→Audiopath→AudiopathとBandの複数選択を確認した。メイン窓に対する選択色の画素範囲は初期 `696,386–1095,409`、次の行 `696,410–1095,433`、複数選択ではそこに `696,434–1095,457` が追加された。先行候補と一致。Escで閉じてProjectと両SGPのハッシュを維持した。
- **トラック追加**。Command＋Shift＋T、Shift＋↓でBandとChordを選び、一度Esc。再表示して確定し、Undoで両方を取消し、Redoで復元した。編集したSGPは両候補で `c561e1a4f8914c8d9c44eaa6110b35bbd62bc31f3f466d8704c306e436084edc`。別起動でChordと2つのBands行をAXで確認した。
- **PChannel**。日本語900 pt・2×で上の編集済みSGPを含むProjectを複製し、TimelineのBand1からAdd/Remove PChannelsを開いた。17を追加して選択、Cancel後の再表示で17が消え、元Projectのハッシュを維持した。可視化前に専用NSViewを接続できるよう修正し、初期と再表示で旧 `PChannel choice rows` のログが出ないことを確認した。PChannel一覧のToolGraph・Muteの入口は追試する。
- **設定の表見出し**。英語900 pt・2×のメイン窓からCommand＋, でSettingsを開き、Keyboard Shortcutsを選んだ。Command列の背景・文字の座標と範囲を比較し、背景の代表RGBは通常 `238,238,238`、ホバー `229,229,229`、押下 `212,208,200`、解放で `229,229,229`。両候補で一致。ウィンドウ全体の初期画面は830,128画素中6,591画素が異なり、文字輪郭を含むRGB成分差の最大は110。背景と列の旧描画名は先行候補にのみ出た。表セル、カテゴリー一覧、他文書の表見出しは既存経路。

証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/` の `choice-list-regressions/`、`pchannel-row-tests/`、`settings-header-tests/`。各ディレクトリに通常操作のスクリプト、画像、AX、実行ログ、保存後のハッシュを保管した。アプリ試作の有効Releaseは全160 CTestが成功した。

## Metronomeの独立した候補一覧

`Count Study.pro`（`e80b914e25e99d99ddefef4e7da7806fa2647c4aaa4363e2124011c657102440`）を、設定 `a3a8096005b8ca2b04f99516a190b415368ed390d5caec273ca5a6eac23b9208` の別コピーで開いた。英語1280 pt・Retina 2×。比較基準は `816576df…`、試作の展開arm64実行ファイルは `2363a56ca4a256ac96eb01e7fc2124dfffe3131f49f4168564fd42bc108ff180`、アドホック署名ZIPは `fa365a74a7b2b99363d8bbdb365bffde9579fee631fe2a71cd02fe19fa4375ed`。上の起動設定に `PRODUCER_NATIVE_CHOICE_LISTS=1` を加えた。候補を開いてフォーカスを渡した直後に専用NSViewを接続した。旧 `Combo list items` の描画ログは先行候補にのみあり、試作では各開放に `Detached choice list rows: dedicated Reskia NSView` を記録した。独立窓、枠、スクロールバーは移行用のpeerが保持する。[以前の同条件試験](macos-reskia-appkit-auxiliary-2026-11-29.md#メトロノームの長い選択一覧)

Metronomeを右クリックしてMetronome Optionsを開き、Beat One Note valueをクリックした。両候補で一覧は画面座標 `(624, 376)` の173×86 pt、選択色の矩形は撮影領域内 `2,2–327,25 px`。同じ位置で14回ホイール入力を送った。下矢印の後にEscを押すとC 3のKick Drum 1を保持し、フォーカスは元のコンボに戻った。再度開いて同じ量をスクロールし、B 1の行をクリックすると一覧が閉じてフォーカスが戻った。設定をOKで保存し、別起動でB 1を復元した。Projectと参照ファイルは入力と全バイト一致した。

画面の59,512画素のうちRGB差は初期5,614画素、スクロール後と確定直前は各1,131画素。初期の7行の字形をしきい値で比較すると、文字の幅は最大1物理pxの差で、上端が1物理px上に動いた。選択領域、スクロール後の表示行、クリップ位置、クリック領域は一致した。有効Releaseの全160 CTestとReskiaなしのReleaseの全159 CTestが成功した。

証拠は `detached-choice-rows-focus/` と `detached-choice-tests/` の `input.sha256`、`pixels.txt`、`row-text.txt`、`options-reskia-0/`、`options-reskia-1/`。同じ候補で新規ファイル・トラック追加を再実行し、選択・Esc、Undo／Redoと保存後のSGPを再確認した。証拠は `choice-list-regressions/post-detached-rows/`。独自描画・文字幅で窓を広げる一覧、埋め込み一覧、通常のPopupMenuと階層メニュー、日英の表示に合わせた追試を引き継ぐ。[対象の台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md#juce描画退役の依存追跡段階0)

## Secondaryの候補ポップアップ

先行候補 `816576df…` と試作でCue Aを欠く `Secondary Slots.pro`（`3d204e53303a8bf434900518caf8a007bda505e3182bd5fa2aee0a9d3bd65010`）の独立コピーを英語1280 pt・2×で開いた。設定のSHA-256は `ae869782afd69ecb44a2b120cb71a0f96e8fcb4f93cd9148b7886b6cc4f1ad06`。試作の展開arm64実行ファイルは `a74c3c4455a83ae130531ab506fb7f0f27e176ccd76f9bcf4b51d7993e418dbe`、アドホック署名ZIPは `92e6feb7a8606bf40d33d714f72380622f65aeedb3b02a7e5a15b4645b366a56`。空の場所へ展開して署名を検証し、上のReskia／AppKit設定に `PRODUCER_NATIVE_COMBO_POPUP=1` を加えた。

HostをTreeから開き、Recallで欠落状態を復元して、Secondary Segment 1をクリックした。両候補とも画面座標 `(116, 188)` の149×41 ptで、3行が子文書の上に表示された。Cue Bのホバー色 `#0066b8` は撮影領域の `x=0〜297、y=28〜53` で一致した。24,436画素のうち初期画面は2,241画素、ホバー画面は2,234画素にRGB差があり、最大成分差はそれぞれ116と164。文字の輪郭と、位置・クリック範囲を別に照合した。Escで閉じると欠落状態とPlayの無効を維持し、再表示して右端から選ぶとCue BとPlay有効を確認した。別の作業コピーでは下矢印2回とReturnでもCue Bを選んだ。Esc、マウスとキーボードでの確定の後、AXは元のSecondary Segment 1へ戻った。Projectと参照ファイルは入力と全バイト一致した。

試作の項目描画・ホバー・キー操作と提示はアプリのAppKitパネルを使用した。`Combo popup frame` と `Combo popup items` は先行候補にのみ記録された。移行用ホストが元のコンボの内容、従来互換の幅、選択変更を提供する。他のクラシックコンボと階層メニューは後続。証拠は `native-secondary-popup-hover/`、`secondary-popup-{reference,native}-tests/`、`secondary-keyboard-{reference,native}/`。画像、窓一覧、AX、`input.sha256`、`pixels-checked.txt`、実行ログ、操作の `overlay.zsh` を保管した。Releaseの全160 CTestと旧構成の全159 CTestが成功した。[専用パネル](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm)

### Secondary Segment 1の標準経路の再開用比較

Motifの境界コンボを移した展開候補 `a18abf7154112a373f9aeab20ed4d79371be09d3257fb64bc5cab36e3dbdd803` を `PRODUCER_NATIVE_COMBO_POPUP=0` で起動し、同じ `Secondary Slots.pro` の別コピーを英語1280 pt・2×で開いた。BookmarksからCue A欠落状態を復元し、Secondary Segment 1の一覧を開いた。欄は149×20 pt、一覧は `(116, 188)` の149×41 pt。EscでPlay Secondary 1は無効を保ち、再表示して右端からCue Bを選ぶとPlayが有効になり、割当欄へフォーカスが戻った。実行ログには `Combo popup frame` と `Combo popup items` が残る。試験は機器列挙を省く診断条件で実施した。証拠と再現手順は外部作業ルートの `motif-boundary-combo-native/secondary-standard-baseline/` にある。次は左クリックから専用一覧へ接続し、閉じた欄、欠落・解除、演奏中の無効と保存を照合する。
