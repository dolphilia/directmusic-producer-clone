# Add/Remove Container Filesの親フォーム

## 描画経路と候補

標準Releaseでは `ContainerFilesPaint` がReskiaで親フォームの背景・枠・タイトル、3一覧の見出し、Sort Byのラベル、ステータス、Add／Remove・Reset・OK／Cancelを描き、専用のAppKitビューへ提示する。一覧とSort Byはそれぞれの専用ビューを使う。親フォームはその領域を描画から除き、ホスト側で入力とAXを仲介する。標準Releaseのモーダルから旧AlertWindowを外し、確定時の文書リビジョン確認と編集・保存処理を共用した。[フォームと既存入力](../../apps/desktop/src/editors/ObjectGraphEditor.cpp) · [JUCEを含まない描画実装](../../apps/desktop/src/appearance/ContainerFilesPaint.cpp) · [コンパイル依存](../../local/juce-retirement-dec01/container-files-parent-final-candidate/paint-deps.log) · [未定義シンボル](../../local/juce-retirement-dec01/container-files-parent-paint-undefined.txt)

先行候補の実行ファイルは `ff9a9a9cb54430ff697318265c097118151109c92c60e70bf072d10a8332acfb`。標準Releaseのad hoc署名済みarm64 ZIPは `ad5e651109a91b4feb069f28961bce89f0a4d9030df852c7f7337a0dcf671130`、空の場所へ展開した実行ファイルは `8acf27db96d83474fccf284000892a270298d2901cb2ce40f696070d485afaac`、Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。展開後に署名を検証した。CTestは標準160件、比較構成159件が通過した。[候補と検査](../../local/juce-retirement-dec01/container-files-parent-final-candidate/) · [標準CTest](../../local/juce-retirement-dec01/container-files-parent-final-release-ctest.log) · [比較構成CTest](../../local/juce-retirement-dec01/container-files-parent-final-compat-ctest.log)

## 所属変更と保存

`Script Audition Proof.pro`（`4d26f934db3065735cf100513595caa786076902577493dacbc834d59406927f`）と `Runtime Set.cop`（`a20aca1e25694370c823f14e68aa161e3b891f15db8e03aedfcb875bf834755a`）を試行ごとにコピーした。Treeから `Runtime Set.cop` を開いてAdd/Remove Filesを押した。選択前にAddとRemoveを無効表示し、`Scene Controller.spp` の選択でAddを有効にした。Embedへの追加とRemove、Referenceへの追加とReset、追加後のEscを確認した。Sort Byを開いてEscを押すとフォームを保持し、一覧の選択値を維持した。[比較候補の実行](../../local/juce-retirement-dec01/container-files-parent-reference/) · [移行候補の実行](../../local/juce-retirement-dec01/container-files-parent-final-full/)

`Scene Controller.spp` をReferenceへ追加し、Returnで確定して保存した。Undoは入力、Redoは編集済みCOPに一致した。別起動では同じ所属を復元した。編集済みCOPのSHA-256は両候補とも `7bab0cfcd04e092961e8d7e42a923ec210dd0ba9bd5df95099c05d8441832aef`。独立RIFF読取りで新規参照に元の文書GUIDと相対ファイル名が入り、既存3項目を保持した。[保存と独立読取り](../../local/juce-retirement-dec01/container-files-parent-saved-comparison.json)

## 表示、診断、復旧

英語1280 ptと日本語900 ptそれぞれの1×／2×で、両候補の窓位置・寸法880×414 ptと、3一覧・ボタンの位置を照合した。英語2×の全体差は1,457,280画素中11,560。タイトル、EmbedとReferenceの見出し、Sort By、OK／Cancelの文字幅が一致し、Availableの見出しは1 px差だった。見出しとボタンの輪郭・フォーカスの画素差を記録した。[日英の位置・画素差](../../local/juce-retirement-dec01/container-files-parent-layout.txt) · [英語2×の文字領域](../../local/juce-retirement-dec01/container-files-parent-text-ink.txt)

`--snapshot-container-files` でフォームと各専用ビューを含む1760×828 pxの診断PNGを採取した。SHA-256は `e46a8ab0568735d0de5ff6cfb7f77ccbb2772d27e0f6d6e7988dadfa5cd4d427`。通常画面との差は1,098画素で各チャンネル1階調以下だった。`--snapshot-alert-choices` では開いたSort Byを212×152 pxで採取した。SHA-256は `332933e4a8a719b298bfe56159fd13f4686b1dc95dccc1fdab4718cba898e313`。一覧をEscで閉じた後も所属変更とResetを操作できた。[フォーム診断](../../local/juce-retirement-dec01/container-files-parent-diagnostic/) · [Sort By診断](../../local/juce-retirement-dec01/container-files-parent-sort-diagnostic/)

`PRODUCER_CONTAINER_FILES_SURFACE_FAILURE=initial` で初回にAppKitの状態表示を出し、通常表示へ復旧した。`resize` で2×→1×→2×を往復し、再作成の失敗時に前のReskiaフレームを保持したことをログで確認した。往復前後で1,457,280画素すべて一致した。どちらも復旧後にReferenceへの追加とResetを行い、Escで入力ファイル一式を保持した。[初回失敗](../../local/juce-retirement-dec01/container-files-parent-initial/) · [倍率往復](../../local/juce-retirement-dec01/container-files-parent-resize/)

## 共用の入口

`FarmMusic.spp` のScript Designer → Containerと、`BGDawn.sgp` のSegment Links → PropertiesからAdd/Remove Filesを開いた。`APFarm.aup` の選択とEmbedへの追加、Sort ByのTypeとSize、親フォームの取消しを両方で確認した。Segment Linksでは選択後もReference側のAddとRemoveが無効だった。取消し後のファイル一式は入力と同じハッシュだった。[Script Content](../../local/juce-retirement-dec01/container-files-parent-script/) · [Segment Links](../../local/juce-retirement-dec01/container-files-parent-segment/)

`FarmGameProject.pro` の `Container2.cop` で22件の一覧をスクロールし、矢印とShiftでの複数選択、二件一括のAddとRemove、Sort By、Reset、確定・Undo／Redo・別起動を再試験した。11状態について3一覧ずつ、合計33領域が先行と全画素一致した。両候補の編集済みCOPのSHA-256は `bc51b9a0899c4a784b8ca198c64fccf71f8a8a9f07e2b9135ce4150f0b58c095`。独立RIFF読取りで `BGNight.sgp` のEmbed、`BGDawn.sgp` のReference、各相対パスとGUIDを確認した。[先行候補](../../local/juce-retirement-dec01/container-files-parent-regression-reference/) · [移行候補](../../local/juce-retirement-dec01/container-files-parent-regression-standard/) · [33領域の比較](../../local/juce-retirement-dec01/container-files-parent-list-comparison.json)
