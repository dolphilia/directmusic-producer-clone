# JUCE描画退役中の接続試験と比較準備

2026年12月5日。退役中の製品ターゲットから独立した試験を更新し、退役完了候補で使う比較素材を外部作業ディスクへ複製した。 [退役後の導入計画](../plans/macos-post-juce-integration-plan.md)

## 独立試験の結果

| 順序 | 確認結果 |
| --- | --- |
| ファイル貼り付け | macOSの試験専用ペーストボードに、既存の試験ファイルのURLとテキストを載せた。単一／複数と順序、日本語と空白を含むパス、コンテキスト破棄後の実ファイル読込みを照合した。受け取り前に貼り付け先またはペーストボードを切り替え、結果が破棄されることを確認した。 |
| Open／Save | AppKitの選択応答を試験入力として `libfiledialogbridge` のOpen結果からRIFFデータを読み、Save結果のパスへ `libatomicwrite` で新規公開した。出力は入力と全バイト一致した。Saveの取消しと親窓の閉鎖では一時ファイルも出力も残らなかった。 |
| 保持型UIと窓管理 | `windowhost` の主窓と親付き補助窓の間で、同じ一覧と入力欄のビューを移した。キーウィンドウ離脱通知とmacOSメニュー開始のコールバックで親子メニューが閉じ、入力欄がクリックを受け取れる状態に戻った。浮動窓のネイティブ閉鎖要求を保留し、取消しでは浮動窓の入力欄、承認ではドックへ戻った入力欄へフォーカスが復帰した。 |

接続試験のReleaseとASan／UBSanでCTest各7件、保持型UIのReleaseで純C・AppKitのCTest各1件が通過した。接続試験のサニタイザ構成は `detect_leaks=0` で実施した。AppKitの二窓試験は透明な窓を使い、離脱通知とネイティブメニューのコールバック、確認シートに相当する回答は試験コードから送った。 [接続試験の再現手順](../../apps/library-connection-tests/README.md) · [二窓デモの手順](../../apps/retained-ui-prototype/README.md)

Finderでのコピー操作と、実パネル上でのOpen／Saveの確定は未確認。実パネル用バンドルはビルド済み。LaunchServicesでの起動失敗と画面操作のタイムアウトを記録し、選択から保存までの自動試験はAppKitの選択応答を差し替えて実行した。保持型UIのmacOSメニューと確認シートも手操作の照合が残る。

## 退役完了候補で使う比較素材

`/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/post-juce-comparison-2026-12-05.qDRgll/` に複製した。既存のProjectフォルダーは複製元と全ファイル一致し、`SHA256SUMS` の16件は全件一致した。本番比較の各試行ではこのディレクトリから新しい作業コピーを作り、元のハッシュを確認する。 [Project Treeの素材と従来の操作](macos-juce-retirement-project-tree-menus-2026-12-03.md) · [View切替の素材と従来の操作](macos-juce-retirement-menu-dismissal-2026-12-04.md) · [SMF素材](../../tests/fixtures/smf/README.md)

| 比較 | 素材と操作 | 記録する値 |
| --- | --- | --- |
| Finderから貼り付け | `meter/Meter Study.pro` の新しい作業コピーを開き、Finderから `paste/日本語 Segment.sgp` をコピーしてTreeに貼り付ける。別の作業コピーで、二つの `.sgp` と `Unsupported.txt` の混在も試す。元のSGPは `DenseStrips.sgp` と `DockTarget.sgp`。 | メニューの有効状態、受理したパスと順序、生成ファイル、選択行、保存後の別起動。 |
| Open／Save | `smf/RunningStatus.mid` を `Import Standard MIDI File` から開く。読み込んだ文書から `Export MIDI File...` で空の出力ディレクトリに書き出す。別試行でOpenとSaveを取り消す。 | 初期フォルダー、選択パス、戻り先のフォーカス、同じ候補の再実行での出力ハッシュ、取消し後の出力有無。 |
| ドック／浮動メニュー | `tree/Windows Focus Baseline.pro` のProject Treeで右クリックとShift＋F10から `Sort Tree` を開き、Escを2回送る。同じ操作を浮動表示で行う。`meter/Meter Study.pro` で窓内ViewからmacOSのFileへ切り替える。 | 画面とクリップ、項目の選択と入力先、二段階の閉鎖、OSメニューへの切替とフォーカス。 |

基準採取時に展開候補のコミットと実行ファイルのSHA-256、言語・窓幅・表示倍率、操作結果を記録する。素材と手順は準備済み。退役完了版の結果はその候補で採取する。

## 追試で追加した貼り付け判断と行メニューのAX

1. 純Cの `connection_clipboard_policy` に、対応拡張子の有無、アプリ内コピーの優先順位、読み取り待ち、完了の一度限りの適用を追加した。読み取り中にProject・貼り付け先・クリップボード・アプリ内コピーが変わった場合は結果を破棄し、次の要求を開始できる。貼り付け先が無効になった場合と、取消し直後に古い応答が届く場合も確認した。macOSの名前付きペーストボード試験では、二つの `.sgp` と `.txt` の実ファイルURLを順に受け取り、適合した2件だけを同じ順で読み戻した。拡張子の一覧は現行製品を比較するための試験用で、製品のフィルターは現行実装を使っている。 [接続試験](../../apps/library-connection-tests/README.md) · [現行の取り込み入口](../../apps/desktop/src/Main.cpp)
2. ドックと浮動の行メニューが、保持型UIのフレームから同じ項目名・有効状態・階層・画面上の矩形をAXへ公開するようにした。AppKitの試験では、無効項目の実行拒否、AXからのサブメニュー展開、AXのフォーカスとヒット判定、`Overwrite` の確定、閉鎖後の入力欄への復帰を照合した。Escで閉じたサブメニューを開き直した場合と、一覧を浮動窓へ移した場合に、閉じる前のAX要素が使えないことも確認した。 [二窓とAXの試験](../../apps/retained-ui-prototype/README.md)
3. 前面操作はFinderへの接続時にコンピューター操作セッションが失効した。Finderの実コピー、Open／Saveパネルの確定、実際の確認シートからのフォーカス復帰、VoiceOverでの読み上げは未確認。

追試は既存の外部作業ディスク上の試作ビルドで実行した。接続試験はReleaseとASan／UBSanで各8件、保持型UIはReleaseで純C・AppKitの2件と、ASan／UBSanで純Cの1件が通過した。
