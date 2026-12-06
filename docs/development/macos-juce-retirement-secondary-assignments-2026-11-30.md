# Secondaryの割当コンボと解除メニュー

標準macOS ReleaseのSecondary割当欄に、Segment／Motifの境界で使う `ClassicComboPaint` と `ClassicChoicePopup` を接続した。閉じた欄は固定Reskiaの専用NSView、候補一覧と右クリックの `Clear assignment` はそれぞれAppKitの独立パネルで提示する。候補ID、演奏中の有効状態、Bookmarkへの保存は既存のモデルに渡す。候補の入れ替えやツールバーの親が変わると開いた一覧を閉じる。標準の割当と解除はJUCEのポップアップ生成に入らず、試作用の `PRODUCER_NATIVE_COMBO_POPUP` をソースから削除した。Reskiaなしの比較構成では従来の部品で同じ操作を続ける。[Secondaryの入口](../../apps/desktop/src/appearance/SecondaryToolbar.cpp) · [共用の表示と入力](../../apps/desktop/src/appearance/ProducerLook.cpp) · [独立パネル](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm)

## 候補と素材

比較は候補 `a18abf7154112a373f9aeab20ed4d79371be09d3257fb64bc5cab36e3dbdd803` と展開済みarm64 `394df53006dcf0f62b6d9331e4d1dd3bc08d4e37482b4b8fd951a24d1cd91979`。新候補のad hoc署名ZIPは `c450852bcea0ddc5d7eeffe3507a77bedb2ed6fa8c6d2e03b7006a851bc3ecc8`、同梱の固定Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。空の場所へ展開し署名を照合した。標準Releaseは160 CTest、Reskiaなしの比較構成は159 CTestが成功した。`ClassicComboPaint.cpp.o` と `ClassicChoicePopup_mac.mm.o` のコンパイル依存と未stripシンボルにJUCE参照は0件。製品全体のGUIリンクは段階6の対象。

入力はCue Aを含まない `Secondary Slots.pro`（`3d204e53303a8bf434900518caf8a007bda505e3182bd5fa2aee0a9d3bd65010`）。`Cue B.sgp` は `a93a62fd85b6c8ca7f5b45ea65919855d1f97a15e7c1ccbb2182c949f6b7b270`、`Secondary PCM.wvp` は `5c3ae4d0554709fa8d23abac3f8230b5288115f9a23da212e6210ae848fb3cbc`。Projectとすべての参照ファイルのハッシュは各試行の `input.sha256` に保存した。英語の基準設定は `ae869782afd69ecb44a2b120cb71a0f96e8fcb4f93cd9148b7886b6cc4f1ad06`。両候補で `--ui-settings`、`--open`、`--monitor-probe` を使い、AppKit窓・外枠とReskiaを有効にした。日本語の設定は900 pt、英語は1280 pt。浮動の試行は起動設定の `secondary-dock-float-x/y` で独立窓を表示した。Core Audioの機器列挙が応答しないため、両候補の画面試験は機器照会を省く同じ診断条件で行った。[先行の素材と比較](macos-juce-retirement-common-controls-2026-11-30.md#secondary-segment-1の標準経路の再開用比較)

## 通常操作と保存

1. TreeからCue Bを一度開き、Bookmarksで `Prepared Cues` を呼び出す。Secondary Segment 1はCue A欠落を灰色で表示し、Playは無効。2枠目のChimeは保持される。
2. 一覧を開き、ホバーとEsc、再表示して右端からCue Bへの割当を確認する。Playが有効になり、フォーカスが割当欄に戻る。
3. 右クリックの `Clear assignment` をEscで取り消し、再表示して解除する。下矢印とReturnで再割当し、macOSのDeleteキー（後方削除）で解除する。新候補は解除メニューのEscとクリック後も元の割当欄のAXフォーカスを保持した。先行候補では解除メニューを閉じた直後のAXフォーカスを取得できなかった。
4. Cue Bを割り当て直し、Bookmarksの `Update Bookmark with Current Settings` から更新してSave Project。別起動で同じBookmarkを呼び出すとCue BとPlay有効が復元される。

ドックの保存Projectは先行と全バイト一致し、SHA-256は `188bc3b03b5f10b26f136ca23384a61b274b0977f778d3f4af53c21eb0e35`。Cue Bを通常のExport Audioから0〜30,720 tick、48 kHzのステレオ16-bit PCMへ書き出した。両候補のWAVは全バイト一致し、SHA-256は `ffcec9b994066538215185843d2c50180e42819ffa27659ac55bd2a7c9a844da`。書き出し操作の前後でProject一式が一致した。

## 配置と画素

英語1280 pt・2×のドックでは割当欄149×20 pt、候補一覧149×41 pt、解除メニュー125×21 ptが先行候補と同じ位置に出た。候補一覧と解除メニューの確定は右端近くのクリックで確認した。画素差はRGBのいずれかが変化した画素の数。解除メニューのホバーは先行と同じく行の左右端まで届き、差は文字の輪郭付近に収まった。

| 状態 | 差のある画素／比較範囲 |
| --- | --- |
| 欠落した割当欄 | 900／11,920 |
| 選択済みの割当欄 | 775／11,920 |
| 候補一覧の初期／ホバー | 2,241／24,436、2,234／24,436 |
| 解除メニューの初期／ホバー | 985／10,500、994／10,500 |

日本語900 pt・2×では解除メニューは先行と同じ116×21 pt。差は初期1,514／9,744画素、ホバー1,519／9,744画素だった。浮動表示では候補一覧が206×41 ptに広がり、解除メニューは125×21 pt。候補一覧は先行では浮動ツールバーのpeer内に表示され、試作は同じ位置に独立パネルを表示した。浮動の候補一覧の差は文字輪郭と外枠を含む4,201／33,784画素。右端とキーからの確定、各操作後の割当欄への復帰、保存値と別起動の復元を確認した。同じ物理画面を1×に変更した英語ドックの比較でも割当・解除と保存を照合し、試験後に2×へ戻した。

## 診断と復旧

`PRODUCER_COMBO_POPUP_SURFACE_FAILURE=initial` では一覧の初回サーフェス失敗時のAppKit表示と再描画を採取し、割当・解除、Bookmark更新、保存・別起動を照合した。`PRODUCER_COMBO_SURFACE_FAILURE=initial` では閉じた欄の失敗ログと復旧後の `--snapshot` の全窓PNGを取得した。共用経路への影響はSegmentとMotifの英語2×で再試験した。Segmentでは開閉とAX、Motifでは境界の確定・取消しと保存を確認した。通常のSecondary候補／解除のログはそれぞれ `Classic combo menu` と `Classic combo context menu` の専用パネルを記録した。Bookmark選択・更新は既存の描画経路で操作した。

`kAudioHardwarePropertyDevices` の直接照会は12秒でタイムアウトした。同候補を診断ライブラリなしで起動した `--audio-probe` も18秒で計測ファイルを出さなかった。演奏中に割当が無効になることと停止後の復帰は、機器列挙が応答する通常起動で、Hostを再生しSecondary Segment 1のCue Bを開始して再試験する。範囲WAVの一致は上記のオフライン試験で確認した。

外部作業ルートは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/`。候補、署名、標準CTest、コンパイル依存・シンボル、画素計測、Core Audio照会、1×と2×の倍率ログは `secondary-classic-combo-release/`、比較構成のCTestは `secondary-compat/` にある。素材の各ハッシュ、AX、PNG、実行ログ、保存と再現手順は `secondary-retirement-tests/{reference-matched,reference-ja,reference-one-x,reference-floating-fixed,release-dock,release-ja,release-one-x,release-floating,release-failure,release-diagnostic,run.zsh}`。SegmentとMotifの回帰はそれぞれ `boundary-retirement-tests/candidate-en-secondary-regression/` と `boundary-motif-tests/candidate-en-secondary-regression/` にある。
