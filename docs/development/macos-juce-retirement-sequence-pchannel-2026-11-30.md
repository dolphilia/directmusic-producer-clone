# Sequence Toolbarの編集可能なPChannel欄

2026-11-30。PChannelの閉じた欄を固定ReskiaのNSView、候補一覧を独立したAppKitのNSPanelへ移した。文字側をクリックするとAppKitの単行入力欄が開く。入力とIME、選択とキャレットはAppKitのフィールドエディターが扱い、編集枠はReskiaが描く。確定値や候補の選択は従来のTimelineの編集コマンドへ渡す。標準ReleaseではJUCE側の値保持用ラベルを非表示にし、入力中の文字と候補を専用ビューに提示する。移行用コンボは値とAX、コマンドを仲介する。[Sequence Toolbar](../../apps/desktop/src/editors/Timeline.cpp#L1385) · [共用コンボ](../../apps/desktop/src/appearance/ProducerLook.cpp) · [AppKitの入力と枠](../../apps/desktop/src/appearance/ClassicTextInput_mac.mm)

## 候補、素材、起動条件

| 対象 | SHA-256 |
| --- | --- |
| 旧欄の展開実行ファイル | `ad865e7d6303234b4f430f36443e892015769b4cd065c21f546ab7bbb5db3858` |
| 新欄の展開実行ファイル | `3909b5dc8de45e59af9ddb4f347d8cb41b36033188232ac147a761d8c2d6e3af` |
| 新候補のarm64 ZIP | `65744d0858eb7f2a624b0e5397165e798025a99e20319fc10eafac9df0d4714a` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Windows Focus Baseline.pro` | `5af8367449ffdbb4ce9c66e6d34201bb96b19c8886df48c14a734184f3d9092e` |
| `EditPosition.sgp` | `5e89930a86d29878499001fc5aa84841f235cd88464d9134824db26079d07495` |

標準macOS Releaseで全160 CTest、Reskiaなしの比較構成で全159 CTestに成功した。アドホック署名済みのarm64 ZIPを空の場所へ展開して `codesign --verify --deep --strict` で検証した。両候補は同じ素材から別の作業コピーを用意し、`--open`、`--ui-settings`、`--monitor-probe` を指定した。`application-enable-sequence-toolbar` と `sequence` を1に設定し、AppKit窓・外枠とReskiaを有効にした。画面試験の起動にはCore Audio機器の列挙を省く同じ診断設定を使った。

## 操作、編集と保存

英語1280 pt、日本語900 ptを各1×／2×で比較した。Treeから `EditPosition.sgp` を開いた。PChannelの矢印から16件の一覧を開き、Escで1を保持した。開き直して3を選び、文字側で候補外の `23` を入力してReturnで確定した。`0` を確定した場合と `35` を入力中にEscを押した場合は23を保持した。`24` の入力後に欄外をクリックすると24に更新し、`23` を入力後にTabを押すと23に確定してTransport Controlsへフォーカスが移った。欄の操作だけではProjectのハッシュを保持した。

同じPartでピアノロールをクリックしてOption＋Returnを押し、Cmd＋Sで保存した。独立RIFF照合でPChannel 23の音高60、開始4032 tick、長さ191 tick、Velocity 100のノート1件が追加され、既存の3音と他のファイルを保持した。保存後の `EditPosition.sgp` は旧候補と同じ `0213b46c1ff6b472a91f61d0bb71de8fc4343191043bbe18ac0e41b46c05c8ea`。別プロセスで同じProjectのTreeから開き、PChannel 23のPartとファイルを照合した。[最初の旧欄の採取](macos-juce-retirement-sequence-toolbar-combos-2026-11-30.md#次の作業)

## IMEと診断PNG

日本語900 pt・2×でKotoeriのローマ字入力を使い、欄内の「にほんご」とmacOSの候補窓を採取した。Escで候補を閉じてもPChannelは1を保持した。候補を取り消してABCで23を確定した後、再度IMEで「日本語」まで変換した。候補のReturnはAppKitの編集中の文字列だけに反映し、PChannelは23を保持した。欄のEsc後も23とProjectのハッシュを維持した。候補窓はmacOSが所有する。日本語入力の試験後は元の入力ソースに戻した。

英語1280 pt・2×の `--snapshot` は編集中の `23` と紫色の枠を採取した。診断と画面の同じ124×19 ptを比較すると、9,424画素中171画素にRGB差があり、最大チャネル差は30だった。差の範囲は入力文字とキャレット付近に収まった。AppKitの編集中のAXを `AXTextField PChannel` で確認した。候補一覧とIME候補窓は各ウィンドウの座標を使って画面から採取した。

## 配置、輪郭、復旧

日英とも欄は124×19 pt、一覧は124×80 pt、行高は13 pt。英語は欄の左上が画面座標962,78 pt、日本語はツールバーが折り返して784,108 pt。旧候補と新候補で画面座標、上下関係、矢印と文字側のクリック領域、候補行での確定を比較した。閉じた欄の `PChannel 1` のインク幅は1×／2×とも49 ptで一致した。編集時の文字とキャレット、枠の輪郭には画素差がある。

| 条件 | 閉じた欄 | 一覧 | `23` の編集中 |
| --- | ---: | ---: | ---: |
| 英語・日本語2× | 520 / 9,424 | 3,321 / 39,680 | 1,387 / 9,424 |
| 英語・日本語1× | 230 / 2,356 | 1,450 / 9,920 | 373 / 2,356 |

表は同じ座標で撮影した領域について、旧候補とのRGB差がある画素数と領域の全画素数。英語2×で `PRODUCER_COMBO_SURFACE_FAILURE` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE` に `initial` を指定し、欄と一覧の初回失敗とAppKitの状態経路をログで確認した。一覧の失敗表示 `!` と再描画後の候補は `list-initial-00.png` と `list-initial-02.png` に記録した。`resize` を指定した実行では一覧を開いて2×から1×へ切り替え、直前のReskiaフレームを保持した。復旧後に候補を選び、文字を入力したまま2×へ戻してReturnで確定した。両試験で復旧後の入力・保存と別プロセスの復元まで照合した。物理ディスプレイ間の倍率移動と通常のCore Audio起動は統合試験に引き継ぐ。

## 次の作業

拍子ダイアログの旧欄を先行候補 `865218d0…` で採取した。`Meter Study.pro`（`a83197e19ee6e24f0d6966f7c4743a60837ef023e40ea255338e27a3fec41831`）から `Meter Groups.sgp`（`7b0c9f2556a810a69b7495e5c4084393f75789740060538936238b95e390df32`）を開き、英語1280 pt・2×で第2グループのTimeSigイベントを選ぶ。F11でPropertiesを表示し、拍子ボタンを押すと `Change Time Signature` が開く。Beat 8の欄は54×18 pt、Divide Beat into 2の欄は54×24 pt。各一覧を開き、分割の文字側で一覧外の11をReturnで確定した。親ダイアログをEscで閉じると、ProjectとSGPの入力ハッシュを保持した。次は同じ入口でBeatとDivide Beat intoの欄・一覧の数字と音符・連符の図形を移し、開閉と編集値を比較する。Pattern／Motifの選択専用の拍子設定も確認する。

## 証拠の場所

外部作業ルートは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/`。`sequence-toolbar-pchannel-final/` に署名、ハッシュ、CTest、ビルドと展開物を保存した。`transport-retirement-tests/` の `pchannel-*-reference-checked/` と `pchannel-*-final-normal/` に各倍率条件の画面PNG、欄と一覧の座標、AX、保存・別起動のハッシュがある。画素とRIFFの照合は `pchannel-final-pixels.txt` と `pchannel-final-riff.jsonl`。診断とIMEは `pchannel-en2-final-diagnostic/`、`pchannel-ja2-reference-ime-final/`、`pchannel-ja2-final-ime/`。復旧は `pchannel-en2-final-initial/`、`pchannel-en2-final-initial-screen/` と `pchannel-en2-final-resize/`。次の拍子欄の旧画像と実行手順は `pchannel-next-meter-baseline/` と `pchannel-next-meter-baseline.py` にある。
