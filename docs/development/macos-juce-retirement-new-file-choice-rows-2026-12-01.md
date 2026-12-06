# Create New File(s)の標準候補一覧の比較基準

段階2の1bで、`Start Length Proof.pro` を開いて `Command＋N` を押し、新規ファイルの種類一覧を調べた。署名済みarm64候補 `ab5d46f6ee5095b0beb97d38d3179c64e1ead591b287768f01a52cb509d46c11`、ZIP `1c9896744746a3bdd34942c4991a0587f32ac1abc7166568ea3e87d2905e627f` を用いた。英語・2×で、別作業コピーに同じ `--open`、`--ui-settings`、`--monitor-probe` とAppKit・Reskiaの比較設定を渡した。設定ファイルを再照合したところ、この初回採取のメイン窓は900 ptだった。入力 `Start Length Proof.pro` のSHA-256は `1e606e0a1fc0083d823e0f39a9f1445b55add266bcb95c15b819166847c44204`、主文書 `Segment1.sgp` は `65f0ff1b8dccdb41a8c3e5e077643773d197407848331d4ac200d877ec890b32`。[起動設定と素材](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/new-file-choice-rows-default/>) · [展開候補の署名](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/audiopath-bus-lists-native/>)

種類一覧はProject〜Waveの11行で、各行は200×12 pt。初期の選択から下矢印とShift＋下矢印で移動して複数選択し、Escで取り消した。標準設定と `PRODUCER_NATIVE_CHOICE_LISTS=1` の試験設定で、配置とフォーカス、3つの素材のハッシュは一致した。初期の一覧は139,784画素中5,695画素、矢印移動後は5,699画素、複数選択時は5,707画素に差があった。[標準設定の画像・AX・ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/new-file-choice-rows-default/>) · [試験設定の画像・AX・ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/new-file-choice-rows-experimental/>) · [通常操作の採取手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/probe-new-file-standard-choice-rows.py>)

標準設定では `New file choice rows` と `Choice list frames and focus` の旧描画がともに実行された。試験設定でAppKitに提示されるのは行で、枠と点線のフォーカスには旧描画が残った。[先行試験](macos-reskia-specialised-integration-2026-11-29.md#新規ファイルとトラックの複数追加)

## 標準Releaseの直接描画

種類一覧の行、背景、ベベル、選択とフォーカスの点線を `NativeFramedChoiceList` に移した。行と枠は `ChoiceListPaint` の矩形、文字はSkParagraphで組版し、`NativeEditorCanvas` のReskiaサーフェスを専用のAppKitビューに提示する。標準Releaseの `NewFileForm::paintListBoxItem` と一覧の `paint`、`paintOverChildren` は命令を発行しない。既存のListBoxは行の座標、入力、AXを仲介する。種類一覧に対する旧試験切替の参照を取り除いた。親のフォームと名前欄・ボタンには既存の部品が残る。[フォームと入力の接続](../../apps/desktop/src/editors/NewFileDialog.cpp) · [専用一覧](../../apps/desktop/src/appearance/NativeFramedChoiceList.h) · [ラスタターゲットのコンパイル依存・未解決シンボルと実行ファイル逆アセンブル](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/new-file-choice-rows-japanese/>)

英語1280 ptと日本語900 ptを別々の作業コピーで採取した。Segment2.sgpの入力SHA-256は `a522e62606c0e1ca05ad8a83111280f8af532c5199ad383575ff630581e3f73e`。1台の表示機器で倍率を切り替え、AppKit・Reskiaの比較設定と `PRODUCER_RESKIA_TRACE=1` を使用した。文書作成試験ではCore Audio機器を開かない診断用dylibを読み込んだ。[試験操作・起動時の設定採取](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/verify-new-file-choice-rows.py>) · [各実行の素材、設定、候補のハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/run-new-file-choice-rows-japanese-matrix.zsh>)

1. Command＋Nで種類一覧を開き、下矢印とShift＋下で複数選択する。11行は200×12 pt、一覧全体は202×173 pt。全候補が収まり、中央の行にホイールを入れても位置と表示を保持する。
2. 既定の名前を解除すると空の名前欄が有効になり、OKは無効になる。Returnで確定しない状態と、英語の `Choice Proof`、日本語の `選択確認` の文字入力で確定可能になる状態を確認する。Escで閉じて素材の全ハッシュを比較する。
3. 別の操作でScriptを選んで同じ名前を入力し、Returnで作成する。さらにBandをクリックし、Shift＋下でChordmapも選び、OKで確定する。Projectと3文書を保存し、新しいプロセスでTreeと保存ファイルを照合する。作成はProjectセッションに直接追加される操作で、文書のUndo履歴とは別に扱われる。

当初の候補 `dc7ca44b…` では、2×の日本語で文字の幅が12〜22画素狭かった。新規ファイルの日本語行だけを12.9 ptで組版した候補 `2ea01f190c1d906db55f2b2e77f15b192f2e0a46a81342db3b9bafc8a733fba3` では、2×の差はDLSコレクションが5画素、残る10行は1画素以下になった。ZIPのSHA-256は `a30e029327d3db603b4fa6508ddef4f2ed7f36c16332114bafd0072b43304bf5`。空の場所へ展開し、arm64とアドホック署名を確認した。標準ReleaseのCTestは160件成功した。[調整前の画素と保存値](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/new-file-choice-rows-verification.json>) · [調整後の日本語2×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/new-file-choice-rows-japanese-ja2/>) · [署名とCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/new-file-choice-rows-japanese/>)

## 配置、輪郭、保存値

通常状態、矢印、複数選択、名前欄の有効化、クリックからの確定で、旧・新それぞれのAX座標とヒット領域、一覧と親窓の矩形、行の選択とフォーカスが一致した。点線、選択背景、一覧枠と親窓の重なりを画像で照合した。下表は一覧全体の色差がある画素の数で、文字幅は文字色を閾値処理したインク領域の実測値。[各行の文字幅と下表の集計](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/new-file-choice-rows-japanese-verification.json>)

| 条件 | 初期の差分画素 | 複数選択の差分画素 | 行の文字幅の最大差 |
| --- | ---: | ---: | ---: |
| 英語1280 pt・1× | 2,229／34,946 | 2,231／34,946 | 2画素 |
| 英語1280 pt・2× | 4,872／139,784 | 4,883／139,784 | 2画素 |
| 日本語900 pt・1× | 2,772／34,946 | 2,775／34,946 | 3画素 |
| 日本語900 pt・2× | 7,288／139,784 | 7,272／139,784 | 5画素 |

各条件でEsc後の全入力ファイルと、保存後の別起動前後のファイルがそれぞれ全バイト一致した。独立したRIFF読み取りで、Scriptの名前とVBScript、Bandの16枠、Chordmapの24候補と、Projectの3参照を照合した。Projectの参照ヘッダーが各文書のGUIDとサイズを指すことを確認した。新規GUIDと参照作成時のFILETIMEの位置を正規化すると、同じ言語で旧・新の保存データは全バイト一致し、既存の2つのSegment文書も保持された。文字入力は日英のテキスト確定を扱い、IME候補窓の変換は文字入力の統合試験に引き継ぐ。[入力・保存・復元のハッシュと独立比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/new-file-choice-rows-japanese-verification.json>) · [RIFF比較手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/compare-new-file-choice-rows.py>)

## 診断PNG

英語2×で一覧表示中に `--snapshot-new-file-choices` と `--snapshot-delay-ms 5600` を使い、表示中のAppKit内容を採取した。474×604画素のPNGのSHA-256は `8cf8bb33a697d66ab61282167ae3a76a72e8e5666f8ac99308af6fd7035e37e9`。一覧の139,784画素を通常の撮影と比較し、異なる274画素のRGB差は最大1だった。[同じ状態のPNG、通常撮影とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/new-file-choice-rows-japanese-en2/>)

## 強制失敗と復旧

- `PRODUCER_NEW_FILE_LIST_SURFACE_FAILURE=initial` でCommand＋Nを押し、初回のサーフェス作成失敗とAppKitの `File types unavailable` を撮影した。次のReskiaフレームは無注入の通常一覧と139,784画素すべて一致した。モーダルを新たに作る3回の操作で同じ復旧を経て、文字入力、Scriptの作成と複数作成、保存・別起動まで進めた。[初回失敗の画像、操作、保存ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/new-file-choice-rows-japanese-fault-initial/>)
- `PRODUCER_NEW_FILE_LIST_SURFACE_FAILURE=resize` で一覧を開いたまま2×→1×→2×にした。ログで前のReskiaフレームを保持し、2×の復旧画像は通常と139,784画素すべて一致した。その後も同じ操作で作成・保存と別起動が成功した。両方の失敗ログと復旧後の操作で旧一覧の描画記録は0件だった。倍率の異なる物理画面間の移動は統合試験に引き継ぐ。[倍率と復旧の画像・ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/new-file-choice-rows-japanese-fault-resize/>)

## Treeの入口と共用部品の回帰

検証用Projectに `Type Samples` フォルダを作り、Treeの右クリックからNewを選んだ。Projectを除く10種類の座標とAXが一致し、Escで空のフォルダと素材を保持した。浮動Propertiesを閉じた状態ではフォルダとCommand＋Nの両入口で、Esc後にメイン窓がキーウィンドウへ戻った。レンダラーとAppKitの環境変数、および診断用dylibを外した標準起動でも、同じ10行を撮影し、比較設定の新候補と139,784画素すべて一致した。浮動Propertiesを表示した最初の比較では両候補ともEsc後のメイン窓がキーにならず、試験はウィンドウを再活性化して継続した。この前後関係は外枠の統合試験に引き継ぐ。[旧候補のフォルダ入口](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/new-file-choice-rows-reference-folder-en2/>) · [標準起動の10行とフォーカス](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/new-file-choice-rows-japanese-standard-folder-en2/>) · [フォルダからの再現手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/check-new-file-folder-entry.py>)

Pattern Part Displayの専用一覧も `NativeFramedChoiceList` に置き換えた。候補 `587ffebb…` との英語2×の比較で、Link To Existing PartとChoose Existing PartRefの選択・取消し・フォーカス、保存・Undo／Redo・別起動、19件の一覧のホイールとキー移動を再試験した。短い一覧の5状態と長い一覧の4状態で全画素が一致し、保存・履歴・別起動のマニフェストも一致した。日本語の文字サイズ調整は新規ファイルにだけ指定した。[短い一覧の試験](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-display-framed-list-japanese-regression-en2/>) · [長い一覧の試験](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/pattern-part-display-framed-list-long-japanese-regression-en2/>) · [9状態の照合結果](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/new-file-choice-rows-japanese-verification.json>)
