# Bookmarksの欄・Recall一覧・更新メニュー

Bookmarksの閉じた欄を固定版Reskiaで描き、Recall一覧と `Update Bookmark with Current Settings` を別々のAppKitパネルに提示する。Recall一覧の枠、文字、選択、スクロールバーも固定版Reskiaで描く。選択IDを既存の呼び出し処理に渡し、呼び出し可否は選択時に再確認する。右クリックとShift＋F10の更新は既存ProjectのBookmark履歴と保存を使う。標準Releaseのこの入口では旧 `ChoiceList` やJUCEの更新メニューを生成しない。Reskiaなしの比較構成では従来の画面経路を使う。[Bookmarksの入口](../../apps/desktop/src/Main.cpp#L1876) · [共用部品との接続](../../apps/desktop/src/appearance/ProducerLook.cpp) · [独立パネル](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm)

## 候補と入力

比較元は展開済みarm64 `394df53006dcf0f62b6d9331e4d1dd3bc08d4e37482b4b8fd951a24d1cd91979`、試験候補は `780ad71b1970fdad73df190a13a96cac5407ae1e2cd122a1c781fea36d5a2ce7`。試験候補のad hoc署名ZIPは `d14e4e6ae0c964dcb519d5b4dd51a854cc01ec651c5f2dbd5a2ba70744f930c2`、同梱の固定Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。空の場所へ展開し署名を照合した。標準Releaseの全160 CTestとReskiaなしの比較構成の全159 CTestが成功した。`ClassicComboPaint.cpp.o`、`ClassicChoicePopup_mac.mm.o`、`ScrollbarPaint.cpp.o` のコンパイル依存および未stripシンボルでJUCE参照は0件だった。

`Secondary Slots.pro` は `3d204e53303a8bf434900518caf8a007bda505e3182bd5fa2aee0a9d3bd65010`、英語設定は `ae869782afd69ecb44a2b120cb71a0f96e8fcb4f93cd9148b7886b6cc4f1ad06`。候補ごとに別のProjectコピーを `--open`、`--ui-settings`、`--monitor-probe` から起動した。AppKit窓と固定Reskiaを有効にし、Core Audioの機器列挙を省く診断条件を両候補に適用した。長い一覧は同じコピーの `pbmk` に `Prepared Cues` と同じ参照・設定を持つ11件を追加した素材で、Projectのハッシュは `b7bd4b18dcfc3c6fe71915923773a40a9fbc8ef148d8b1dd87e7b15ff39177c9`。空の一覧は同じコピーから `pbmk` を除いた。各試行のProjectと参照ファイルのSHA-256を `input.sha256` に記録した。

## 操作、保存、復元

1. `Secondary Slots.pro` を開き、未選択のBookmarksを右クリックする。更新項目の無効表示を採取し、Escで閉じる。
2. 左クリックでRecall一覧を開く。ホバーとEscで未選択を保持する。もう一度開き、右端近くのクリックで `Prepared Cues` を呼び出す。Secondaryは4枠になり、Bookmarks欄にフォーカスが戻る。
3. Secondaryを5枠に変え、右クリックの更新メニューをEscで取り消す。Shift＋F10から開き直し、`Update Bookmark with Current Settings` を確定してSave Projectを実行する。Treeへ戻り、Undo後の保存が入力と一致し、Redo後の保存が更新直後と一致することを確認する。
4. 同じ保存Projectを別プロセスで開き、`Prepared Cues` を呼び出して5枠を復元する。

英語1280 pt・2×と日本語900 pt・2×の保存Projectは両候補で全バイト一致し、SHA-256は `d6ca9f363a8ae49ba834fe5b195dfc139a5e0f5c1d4d49400f1703831ecf6f78`。英語1280 pt・1×も同じ保存値になり、試験後は同じ物理画面を2×に戻した。1×の試験でRecallの開閉に合わせて `AXExpanded` が `true` と `false` になることを確認した。参照ファイルは試験前後で一致した。空の素材では欄が無効で、クリックしても一覧が出ないことを確認した。12件の一覧では従来と同じ六行を表示し、ホバーで選択が変わらないこと、ホイール、上下矢印と長押し、つまみのドラッグ、Home／End、Page Down、Returnで末尾のBookmarkを呼び出す操作を照合した。長い一覧の試験では保存ファイルを変更しなかった。

## 配置・診断・復旧

英語の欄は145×19 pt、1件のRecall一覧は145×15 pt、長いRecall一覧は184×80 pt、更新メニューは235×21 ptで、両候補のアンカーと寸法が一致した。12件の一覧のPage Downは第7件を先頭に出して選択し、つまみを下端へ移したときは第7〜12件を表示した。英語2×で測ったRecallと更新項目の文字左端は一致し、幅の差は各行1 px以内だった。1件一覧は738／8,700画素、更新メニューの通常は2,177／19,740画素が異なった。12件一覧は初期9,380／58,880画素、Page Down後は10,247／58,880画素、つまみのドラッグ後は10,197／58,880画素が異なった。差の位置は文字輪郭とスクロールバーに対応する。

日本語2×では更新メニューの左端と高さは一致し、幅は先行204 pt、試験候補203 ptだった。文字は収まっており、両画像の共通する内側範囲では、通常表示の2,838／16,884画素が異なった。

`PRODUCER_COMBO_POPUP_SURFACE_FAILURE=initial` はRecall一覧と更新メニューの初回失敗を強制した。AppKitの状態表示からの再描画、呼び出し、Bookmark更新、保存と別起動を照合した。保存値は通常試行と一致した。閉じた欄は `PRODUCER_COMBO_SURFACE_FAILURE=initial` の失敗ログと復旧後の全窓 `--snapshot` で確認した。通常時のログは `Classic choice list` と `Classic combo context menu` の専用NSViewを記録した。機器列挙が応答する条件で再生中・録音中の呼び出し制限を再試験する。

同じ候補でSecondaryの割当・解除と保存、SegmentとMotifのBoundaryの開閉・確定を回帰試験した。Secondaryで欠落Cue AをCue Bに割り当て直してBookmarkを保存した値は、移行前の試験と全バイト一致した。

外部作業ルートは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/`。候補、署名、CTest、画素計測と倍率ログは `bookmarks-classic-calibrated/`。英語の比較は `bookmark-retirement-tests/{reference,reference-long,reference-scroll,reference-empty,release,release-long,release-scroll,release-empty,release-failure,release-diagnostic}/`、日本語と1×は `bookmark-retirement-tests/{reference-ja-matched,release-ja-matched,reference-one-x,release-one-x}/`。再現手順は同じ場所の `run.zsh` と `copy-bookmarks.py`、回帰は `secondary-retirement-tests/bookmarks-regression/`、`boundary-retirement-tests/candidate-en-bookmarks-regression/`、`boundary-motif-tests/candidate-en-bookmarks-regression/` にある。

## Transportの再開用比較

同じ候補の `Secondary Slots.pro` でTransport Optionsを表示し、Primary SegmentとDefault AudioPathを開いてEscで閉じた。初期値は `Host.sgp: Host` と `Standard Stereo & Reverb`。英語1280 pt・2×でPrimary Segmentの欄は153×19 ptで一覧は153×41 pt、Default AudioPathの欄は148×19 ptで一覧は148×67 ptだった。Project一式は開始時と一致した。欄と旧一覧の画像、窓座標とAXは `bookmark-retirement-tests/transport-baseline/transport-probe/` にある。[再開地点](../plans/macos-juce-rendering-retirement-plan.md#現在の再開地点)
