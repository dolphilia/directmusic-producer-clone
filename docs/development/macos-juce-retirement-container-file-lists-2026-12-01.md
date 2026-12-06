# Container Filesの3一覧

段階2の1bで、Available Files in Project、Embed Runtime、Reference Runtimeの枠と背景、行の選択色、文字を固定Reskiaの `ChoiceListPaint` とSkParagraphに移した。各一覧を専用のAppKitビューに提示し、スクロールバーは既存の `NativeScrollbar` を使う。標準Releaseではこの3一覧の `ListBox::paint`、枠と `paintListBoxItem` に描画処理がない。JUCEのホストは行の矩形、クリック、複数選択・キー、スクロールとアクセシビリティを仲介する。見出し、ボタンと親窓の描画は別の台帳行で扱う。比較構成は元の3一覧を使用する。[実装](../../apps/desktop/src/editors/ObjectGraphEditor.cpp) · [文字と選択色](../../apps/desktop/src/appearance/ChoiceListPaint.cpp)

## 候補と素材

| 対象 | SHA-256 |
|---|---|
| 比較arm64実行ファイル | `50ccef52ddb66612b40af65343d9539b3df06a539d3d5eb47b9db4b22892e317` |
| 比較ZIP | `d5f03554f9f34d235aa1f07d2b642ed01c50b69c6e0bdcab61e73c786178fd9b` |
| 作業候補arm64実行ファイル | `b579ad517d122999632fde8dd03febf75f1941b427e4096748813d2df4ea7b69` |
| 作業候補ZIP | `1e55063b858715cd87fce5563b2299eb67bab54900c578645654c9a6f259671e` |
| 固定Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `FarmGameProject.pro` | `e36e111133304bc1a1a86d81bc7d63a33312412e8c41a188efa135fcb029698a` |
| `Container2.cop` | `92e8642511325f8937c5719f562c5267b36bb6afe573953e85d3af77afd39f5e` |
| `FarmMusic.spp` | `d2ed2e84c202203d6b8b8ff75ef2b769c79868f848748fb2ef7df84a930b3577` |

署名済みZIPを空の場所に展開し、arm64とアドホック署名を確認した。標準Release 160件、比較構成159件の全CTestを通過した。両候補の別の作業コピーに24素材ファイルを用意し、Sort Byの受入と同じ `--open`、`--ui-settings`、`--monitor-probe`、AppKit・Reskiaの実行設定、画面試験用の音声ハードウェア無効設定を使った。[候補、署名と標準CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/container-file-lists-final/>) · [比較構成CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-container-file-lists-ctest.log>) · [比較素材の来歴と実行設定](macos-juce-retirement-container-sort-2026-12-01.md)

比較候補は3一覧の通常表示から `Container file chooser rows`、`Scrollbar track`、`Scrollbar buttons` を実行した。作業候補の同じ操作のログでは3経路とも0件だった。展開済みの作業候補の一覧背景、枠と行の旧コールバックを逆アセンブルし、全て即座に戻ることを確認した。 `ChoiceListPaint` と `ScrollbarPaint` のコンパイル依存と描画アーカイブの未解決シンボルにもJUCE参照は0件だった。[旧コールバック](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/container-file-lists-final/old-paint-callbacks.txt>) · [描画依存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/container-file-lists-final/native-paint-deps.txt>) · [未解決シンボル](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/container-file-lists-final/native-paint-symbols.txt>)

## 英語1280 pt・2×の通常操作

Treeの `Container2.cop` をReturnで開き、Add/Remove Filesを押した。Available Filesでスクロールの上下端を通り、22候補を確認した。BGDawnをクリックし、下矢印とShift＋上矢印でBGNightとBGDawnの範囲を選択した。Embedに追加して選択行を外し、Typeへ並べ替えてBGNightをEmbed、BGDawnをReferenceに入れた。Sizeでも所属を保持し、Resetと再度の編集、OK、Undo／Redo、保存、別起動を比較した。両候補の別作業コピーで素材、変更、Undo、Redo、復元時の全ファイルのバイトが一致した。保存した `Container2.cop` のSHA-256は `bc51b9a0899c4a784b8ca198c64fccf71f8a8a9f07e2b9135ce4150f0b58c095`。[比較候補の画面とハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-list-baseline-en2/>) · [作業候補と通常操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-list-final-en2-diagnostic/>) · [再現手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/check-container-file-lists.py>)

3一覧の外形は旧・新とも幅182／182／184 pt、高さ240 pt。先頭行は22 pt、Available Filesのスクロールバー込みの有効な行幅は172 pt。22候補・選択行・ボタンのAX矩形と重ね順を比較した。Available Filesの初期画像は174,720画素中8,453画素に差があった。外枠・空白とスクロールバーは一致し、文字の輪郭に差が集中した。先頭10行の文字幅は両候補で一致し、文字上端は0〜1画素差だった。空のEmbedとReferenceは全画素が一致した。[初期一覧と行矩形](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-list-final-en2-diagnostic/initial.ax>) · [新旧画像の比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-list-baseline-en2/initial-available.png>)

`--snapshot-container-files` で同じAppKitウィンドウを1760×828画素で撮影した。通常画面との共通領域はAvailable Filesの174,720画素中1,183画素に最大RGB差1があり、EmbedとReferenceは全画素が一致した。[診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-list-final-en2-diagnostic/diagnostic.png>) · [同状態の通常画面](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-list-final-en2-diagnostic/diagnostic-state-available.png>)

## 日英1×／2×の照合

英語1280 pt、日本語900 ptの各倍率で、22候補のスクロール上下端、矢印と複数選択、Remove、Reset、所属を保った並べ替え、履歴・保存・別起動を再試験した。全4条件で候補の一覧・ボタンのAX状態とスクリーン座標、保存した24ファイルが一致した。初期Available Filesの差分は2×で174,720画素中8,453画素、1×で43,680画素中3,739画素、空のEmbedとReferenceは差分0画素だった。[英語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-list-final-en1/>) · [日本語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-list-final-ja1/>) · [日本語2×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-list-final-ja2/>)

## 失敗復旧と保存値の独立照合

`PRODUCER_CONTAINER_LIST_SURFACE_FAILURE=initial` で3一覧すべての最初のサーフェス作成を失敗させ、AppKitの状態表示を撮影した。別起動で `resize` を指定して同じ画面の倍率を2×→1×→2×と変え、3一覧で前のReskiaフレームを保持したログを確認した。倍率往復後は、Available、Embed、Referenceの通常画面が合計526,080画素で往復前と完全に一致した。どちらも復旧後に同じ所属の編集、取消し、履歴、保存を行い、別起動で復元した。[初回の状態表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-list-final-initial/initial-status.png>) · [倍率往復](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-list-final-resize/>) · [全条件の画素・保存比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-list-verification.json>)

保存したRIFFを独立に読み取り、BGNightはEmbed、BGDawnはReferenceに入り、それぞれの相対パス・GUIDが元のSGPと一致した。Embed側に `cobu=0` があり、Reference側にはこのチャンクがなかった。2件を除いたRIFFはUndo後の保存と一致した。[RIFFの照合手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/verify-container-file-lists.py>)

## Script ContentとSegment Links

英語1280 pt・2×で、`FarmMusic.spp` のScript Designer → Containerと、`BGDawn.sgp` のSegment Links → Container PropertiesからAdd/Remove Filesを開いた。両候補でAvailableからAPFarmを選んでEmbedに追加し、TypeとSizeに切り替えてから親ダイアログを取り消した。選択行のクリック領域、所属先、AX状態は一致した。空のSegment LinksではAvailableの選択後もReference側の追加ボタンが無効だった。取り消し後に全ファイルのハッシュを保持した。[ScriptとSegmentの通常画面、選択・無効と画素差](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-list-shared-verification.json>) · [共用入口の再現手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/check-container-file-lists-shared.py>)

共用の `ChoiceListPaint` の変更前後で、Groove Level PropertiesのEmbellishmentを英語2×で再試験した。初期、矢印、Custom、End、別起動の6画像は各43,400画素すべて一致した。入力、履歴、保存と別起動後のファイル一式も一致した。[Grooveの操作と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-list-groove-regression/>) · [6状態の画素比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-list-groove-regression-pixels.txt>)

既定の起動経路でも3一覧を開いた。AppKit窓、AppKit枠、Reskiaの共通部品と文書描画の4環境変数を指定しない試行で、3一覧の初期画像は上記の英語2×と526,080画素すべて一致した。BGNightをEmbedに入れてEscで閉じ、入力と同じ全ファイルのハッシュを確認した。[既定の起動設定、画像と保存前の記録](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/container-list-default-overrides-off/>)
