# Container Designerの名前・操作部品とオブジェクト一覧の描画退役

2026-12-02（日本時間）。独立COP、Segmentの埋め込みContainer、Script ContentのContainerで、名前入力をAppKitへ、No Loads、操作ボタン、案内とオブジェクト一覧をReskiaへ移した。JUCEの操作部品とリストはクリック、キー、スクロールとAXを仲介する。リストの描画とスクロールバーはAdd/Remove Filesの既存実装と共用し、文書の親画面と名前欄はAudioPath・ToolGraphと共用する。比較構成は従来の入力と描画を使う。[Containerの実装](../../apps/desktop/src/editors/ObjectGraphEditor.cpp) · [親画面の共用実装](../../apps/desktop/src/appearance/NativeDesignerControls.h)

## 候補と素材

比較候補はToolGraph Designerを受け入れた `df5393ce…`。標準候補の署名済みZIPのSHA-256は `3a09e9b0cbe20d86ed638407a21a1097a18f48bcb743cc03211f351e545bfde8`。新規展開したarm64実行ファイルのSHA-256は `90bfd7a4905f1d78bb323c2b6de50915f35461e54f1407bb98148c167e8324bf`。展開先でコード署名を検証した。標準ReleaseのCTest 160件と比較構成159件が通過した。[候補とハッシュ](../../local/juce-retirement-dec01/container-designer-candidate.5jutwN/sha256) · [標準CTest](../../local/juce-retirement-dec01/container-designer-candidate.5jutwN/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/container-designer-candidate.5jutwN/compat-ctest.log)

| 入力 | SHA-256 |
| --- | --- |
| `Container ToolGraph Proof.pro` | `46fa2ed458280ceca2fe45d6bd8d50aa64f8eb17642db7012c5d92c1b082f76e` |
| `Showcase.cop` | `3e916c025448bea2a7188d27f305ee31fcbf6d2ac0df06ba6859eaf88135c812` |
| `Alias Arrangement.sgp` | `7a7eb221c2b55aae1e1f0305c3a04dc5c337c3764a4c386d27760fe5e55f5ea` |
| `Velocity Split PCM.dlp` | `dcffa32dcaa5a09fa137a31955a5f0a9d8323fe9b37ef5d71bbcb192bdbf6f36` |

独立文書 `Showcase.cop` はSegment参照とDLSの2件を含む。埋め込み `Embedded Library` はDLSの1件を含む。スクロール比較は独立COPのSegment参照から40件の異なるAliasを加えた42件の作業コピーを使う。Script Contentは先行の `Script Audition Proof.pro` に含まれる `Scene Controller.spp` を使う。[Containerの比較基準](macos-juce-retirement-toolgraph-designer-2026-12-02.md#次の比較基準) · [Script Contentの素材](macos-juce-retirement-content-identifier-2026-12-02.md)

## 操作と保存

独立名を `容器 Ver.5`、埋め込み名を `内蔵素材 Ver.5` に変更し、両文書でNo Loadsを反転した。名前の取消しと履歴、選択したSegmentのResolve、Add/Remove Filesの取消しを照合した。埋め込みのDLSを外して空の一覧と無効な操作ボタンを確認し、Undoで戻した。所有者ごとにCOPとSGPを保存し、別起動で値と行を読み戻した。Script Contentは `Script Assets Ver.5` としてScriptに保存し、別起動のContainerボタンから開き直した。[操作手順](../../local/juce-retirement-dec01/container-designer-proof.D4OxwJ/designer.py)

日英の改名とNo Loadsを保存したCOP・SGPと、Script Contentを改名したSPPは先行と全バイト一致した。独立RIFFでCOPとSGPの `DMCN` は `UNFO/UNAM` と `conh` だけが変わり、SPPでは `DMSC/DMCN` の `UNFO/UNAM` だけが変わった。Assign to PrimaryでSegmentに独立COPを組み込んだSGPも先行と全バイト一致し、Undoと再保存で入力の全ファイルに戻った。Export Runtimeで保存した `Showcase.con` は先行と全バイト一致し、SHA-256は `3a858d14cabdf98484e7e61b0d4ec1359b794f4d4ca30f9e46c260602747ff82`。書き出し前後で入力ファイルのSHA-256は一致した。[独立とSegmentのRIFF](../../local/juce-retirement-dec01/container-designer-proof.D4OxwJ/english-riff.txt) · [ScriptのRIFF](../../local/juce-retirement-dec01/container-designer-proof.D4OxwJ/script-riff.txt) · [割当のRIFF](../../local/juce-retirement-dec01/container-designer-proof.D4OxwJ/assignment-riff.txt) · [実行用CON](../../local/juce-retirement-dec01/container-designer-proof.D4OxwJ/runtime-export/Showcase.con)

## 画面、入力と復旧

英語1280 pt・日本語900 ptの1×／2×でボタン、チェックと見えている行のAX名、矩形、有効状態を照合した。名前欄はAppKitの編集欄として `Container Name` をAXに提示し、矩形が従来の各辺より1 pt広がった。独立の名前からTabでExport Runtimeへ移り、続けてNo LoadsにフォーカスしてSpaceで切り替えた。比較候補のNo Loadsはクリックで同じ保存値に揃えた。日本語IMEの「あこ」の変換とEscによる取消しを確認した。空の一覧の比較領域210,000画素は先行と一致した。42件の独立COPの一覧ではEndで最後のAliasを選んで表示し、Homeで先頭に戻った。行・文字の画素差は実行記録に残した。[英語のAXと画素](../../local/juce-retirement-dec01/container-designer-proof.D4OxwJ/english-pixels-ax.txt) · [日本語のAXと画素](../../local/juce-retirement-dec01/container-designer-proof.D4OxwJ/japanese-pixels-ax.txt) · [長い一覧](../../local/juce-retirement-dec01/container-designer-proof.D4OxwJ/scroll-pixels-ax.txt) · [IME](../../local/juce-retirement-dec01/container-designer-proof.D4OxwJ/final-ja/ime-composing.png)

日英の診断PNGに名前の確定値、オブジェクト行、No Loadsとボタンを記録した。名前欄内の文字のない領域は英語46,960画素、日本語16,560画素で実画面と一致した。親画面の初回描画失敗ではAppKitに状態を表示した。一覧は2×から1×への再作成を強制失敗させ、直前のフレームを保持するログを確認した。両方とも復旧後に選択、空の一覧、保存と別起動を再試験した。[英語の診断PNG](../../local/juce-retirement-dec01/container-designer-proof.D4OxwJ/final-en/diagnostic.png) · [日本語の診断PNG](../../local/juce-retirement-dec01/container-designer-proof.D4OxwJ/final-ja/diagnostic.png) · [初回復旧の比較](../../local/juce-retirement-dec01/container-designer-proof.D4OxwJ/initial-pixels-ax.txt) · [倍率変更の復旧比較](../../local/juce-retirement-dec01/container-designer-proof.D4OxwJ/resize-pixels-ax.txt)

## 音声

別起動してPlay Aliasから `Start` を実機のCore Audioで試聴した。48 kHzでDLS発音48,000フレーム、ピーク0.009934675879776。終了後は無音となり、ルーティング欠落、外部コールバック欠落、描画期限超過は0件だった。0〜3,072 tickの書き出しは48 kHz・16-bitステレオ96,000フレームで、先行と全バイト一致した。WAVのSHA-256は `85b979e1667b23203c6b786fedf072475b96936d34c6f101bdf8a928e37a9215`。音響録音・聴取と倍率の異なる物理ディスプレイ間の移動は統合試験に引き継ぐ。[試聴比較](../../local/juce-retirement-dec01/container-designer-proof.D4OxwJ/alias-playback-match.json) · [範囲WAV](../../local/juce-retirement-dec01/container-designer-proof.D4OxwJ/range-audio-hashes.txt)

署名候補、素材、画面、保存文書とWAVをCT2000X8に保管した。コピーの署名と検証資料1,173ファイル、候補132ファイルのSHA-256を照合した。[保管台帳](../../local/external-storage/juce-retirement-container-designer-2026-12-02.tsv)

## 次の比較基準

同じ候補で `Script Audition Proof.pro` の `Scene Controller.spp` をTreeから開き、英語1280 pt・2×でScript Designerの親画面を採取した。Script Properties、Container、Message Window、Refresh、RoutineとVariableの表示を記録した。標準設定と `PRODUCER_NATIVE_SCRIPT_SOURCE=1` で別々に起動し、後者でAppKitのテキストビューを使うログを確認した。両試行で採取前後の入力ファイルのSHA-256が一致した。[標準設定の画面](../../local/juce-retirement-dec01/script-designer-survey.9tdVhT/default-en/script-designer.png) · [AppKit入力の試験設定の画面](../../local/juce-retirement-dec01/script-designer-survey.9tdVhT/native-en/script-designer.png) · [AppKitの実行ログ](../../local/juce-retirement-dec01/script-designer-survey.9tdVhT/native-en/runtime.log)

## 2026-12-05の独立Container一覧

独立方式の `Showcase.cop` では、オブジェクト一覧をAppKitの文書ホストへ載せた。AppKit側がポインター、キーボードによる選択、スクロール、AXの一覧と行を扱う。共用のReskia描画を使い、選択を既存のContainer文書へ渡す。参照プロパティを閉じると一覧へフォーカスが戻る。文書の他の操作部品と、共有方式・埋め込みContainerは既存の入力を使う。[独立方式の一覧](../../apps/desktop/src/editors/ObjectGraphEditor.cpp) · [共用AppKit一覧のフォーカス](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `4911d958ff9a6b908946ee3196c4fd5fa4be88c6232eb30faf02675bd6c912a5` |
| 署名済みZIP | `b190e9ad175821e79b0d8484761e6a90ed51724b2aac34a43420fa6becbb5c9f` |
| 監査用再リンクと署名済み実行ファイルの `__TEXT,__text` | `f625bfcc393dbefb03a7ae064eed7ce9e16031210348728c3ef1c02a3382956b` |

42行の作業コピーでEndの最終行とHomeの先頭行を、英語1280 pt・2×の共有と独立、日本語900 pt・1×の独立で確認した。各試行で素材のSHA-256は開始時と一致した。日本語1×の独立では一覧の初回サーフェス作成を失敗させ、AppKitの状態表示後に同じ操作を完了した。英語2×の独立で先行 `604903e3…` と比較し、開始・最終行・先頭へ復帰した3画面それぞれで、行と背景の2,477,140画素が一致した。縦スクロールバーの比較領域45,786画素では、開始・最終行・先頭へ復帰した順に5,262・5,238・5,262画素が異なった。先行と候補の上下矢印およびつまみを撮影した。[42行と初回復旧の記録](../../local/juce-retirement-dec01/appkit-native-container-object-list-proof.BppR5S/) · [先行の縦スクロールバー](../../local/juce-retirement-dec01/appkit-native-container-object-list-proof.BppR5S/reference-list-rail.png) · [候補の縦スクロールバー](../../local/juce-retirement-dec01/appkit-native-container-object-list-proof.BppR5S/candidate-list-rail.png)

通常の2行のCOPではAppKitの `AXOutline` と各行を照合した。参照行をダブルクリックし、参照プロパティをEscで閉じた後、EndでDLS行に移るとPlay Aliasが無効になり、HomeでSegmentに戻ると有効になった。改名を保存して別起動し、名前と2行を読み戻した。保存の変更対象は `Showcase.cop` だけだった。先行で同じ操作を行った保存COPと全バイトが一致し、SHA-256は `a4f0c0551476969ed601f1e7acdba0f13d489dc5af0bccccb7f25e3faa9bfbc7` だった。[参照プロパティ、フォーカス復帰と保存](../../local/juce-retirement-dec01/appkit-native-container-object-list-proof.BppR5S/candidate-reference-en2-r2/) · [保存COPの照合](../../local/juce-retirement-dec01/appkit-native-container-object-list-proof.BppR5S/saved-cop-comparison.sha256)

標準ReleaseのCTest 160件と比較構成159件が通過した。製品側74オブジェクトの描画・文字・画像への直接参照、描画ライブラリ140オブジェクトのJUCEヘッダー依存、製品側81オブジェクトの旧アプリコマンド型への外部参照は0件だった。標準Releaseのリンク入力に `juce_gui_basics` 5オブジェクトと `juce_graphics` 18オブジェクトが残る。[候補、CTestとリンク監査](../../local/juce-retirement-dec01/appkit-native-container-object-list-signed.MjnOMN/)

候補268ファイルと検証資料284ファイルをCT2000X8に保管し、コピーの署名とSHA-256を照合した。[保管台帳](../../local/external-storage/juce-retirement-native-container-object-list-2026-12-05.tsv)

英語2×の独立方式で一覧にフォーカスを置き、Control＋F6で `Alias Arrangement` に切り替え、Control＋TabでContainerに戻った。追加記録47ファイルを照合して保管した。[文書切替](../../local/juce-retirement-dec01/appkit-native-container-object-list-proof.BppR5S/candidate-doc-key-en2/) · [追補の保管台帳](../../local/external-storage/juce-retirement-native-container-object-list-document-key-2026-12-05.tsv)

## 2026-12-05の独立Container文書

独立方式の単独COPで、名前、オブジェクト一覧、チェック、操作ボタン、状態の読み上げを同じAppKit子文書へ直接載せ、文書の埋め込みJUCE peerを外した。文書編集と配置には既存のC++モデルを使う。埋め込みContainerと共有方式の文書は従来の入力経路を通る。[独立Container](../../apps/desktop/src/editors/ObjectGraphEditor.cpp) · [共用操作部品](../../apps/desktop/src/appearance/NativeDesignerControls.h) · [キー順とSpaceの受け口](../../apps/desktop/src/appearance/NativeAppKitWindow_mac.mm)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `5561c6842f6fdadcf212068db626441dacd2636b733ffe1e07381b5c4b1bf264` |
| 署名済みZIP | `3a975921cc14f89e1c05ca334aea55e516390bdfbc9111d29a1a39586bb394a0` |
| 監査用再リンクと署名済み実行ファイルの `__TEXT,__text` | `33d2d661b25c48b322f4c3a911766106eea76e19c1dbaba664ba13d735889d24` |

英語1280 ptで2×→1×→2×と往復し、名前からTabでExport Runtime、Shift＋Tabで名前へ戻る同じ順序を照合した。No LoadsはクリックとSpaceで切り替わり、SpaceでTransportは開始しなかった。Resolveの結果は描画とAXの静的テキストに出た。参照プロパティとAdd/Remove Filesの取消しも確認した。初回候補でAppKit標準のTabが操作ボタンを飛ばす差、途中候補でResolveのAX値が空になる差と、フォーカス中のSpaceがTransportへ届く差を確認した。製品のキー順、状態のAX、操作部品のSpaceの処理で解消した。[独立方式の英語2×](../../local/juce-retirement-dec01/appkit-native-container-editor-proof.Ngu8Za/accessible-independent-en2/) · [初回候補](../../local/external-storage/juce-retirement-native-container-editor-first-candidate-2026-12-05.tsv) · [Tab修正候補](../../local/external-storage/juce-retirement-native-container-editor-keyloop-candidate-2026-12-05.tsv)

独立と埋め込みで改名とNo Loads、独立のUndo／Redo、埋め込みからのDLS行の削除と復元、両方の保存・別起動を確認した。保存COPのSHA-256は `759282db681daaf40ae5e9ddc00293afd65bd45c790e05f1daefb9b570b2863f`、保存SGPは `24eaac04c607390fea0c098d609623d90bb5344c490a71a9c03b5f0a5d30a553` で、両方とも先行 `4911d958…` と全バイト一致した。独立COPからPrimaryへ割当てたSGPを確認し、Undoと保存で入力へ戻した。別起動後のPlay Aliasでは48 kHzのCore AudioでDLS発音48,000フレームを記録し、終了後の出力ピークと外部callback欠落、期限超過、ルーティング欠落は各0だった。[保存文書の照合](../../local/juce-retirement-dec01/appkit-native-container-editor-proof.Ngu8Za/saved-accessible-documents.sha256) · [Primary割当と履歴](../../local/juce-retirement-dec01/appkit-native-container-editor-proof.Ngu8Za/accessible-assignment-en2/)

日本語900 pt・1×で独立文書の参照プロパティと一覧復帰、改名と別起動を確認した。英語2×の共有方式では42行の先頭・末尾と操作前後のSHA-256を照合した。独立の英語・日本語の文書と実行状態でpeerなし、共有で共用入力peerありを確認した。標準160件と比較159件のCTestが通過した。監査対象の製品オブジェクトの描画・組版および旧アプリコマンド参照は0件。残る編集peerが `juce_gui_basics` 5オブジェクトと `juce_graphics` 18オブジェクトを使用する。[日本語の独立文書](../../local/juce-retirement-dec01/appkit-native-container-editor-proof.Ngu8Za/accessible-independent-ja1/) · [共有の42行](../../local/juce-retirement-dec01/appkit-native-container-editor-proof.Ngu8Za/accessible-shared-en2/) · [候補と監査](../../local/juce-retirement-dec01/appkit-native-container-editor-accessible-signed.ntARKH/)

英語2×でExport Runtimeを操作し、保存した `Showcase.con` は先行と同じSHA-256 `3a858d14cabdf98484e7e61b0d4ec1359b794f4d4ca30f9e46c260602747ff82` だった。書き出し前後の素材は全ファイルが同じだった。日本語1×で親の初回描画を失敗させ、AppKitの状態表示と復旧後の参照プロパティ、改名、保存と別起動を確認した。[Export Runtime](../../local/juce-retirement-dec01/appkit-native-container-editor-proof.Ngu8Za/accessible-runtime-export-en2/) · [日本語の初回復旧](../../local/juce-retirement-dec01/appkit-native-container-editor-proof.Ngu8Za/accessible-initial-ja1/)

英語2×の共有・独立でSequenceの上下矢印、つまみ、57→58→57、ドラッグ57→87.495と、Muteの0→1→0を同じ候補で再確認した。候補269ファイル、Container検証797ファイル、スクロール検証113ファイルの署名とSHA-256を照合し、CT2000X8へ保管した。[スクロールの回帰](../../local/juce-retirement-dec01/appkit-native-container-editor-rails.HfFnlD/) · [保管台帳](../../local/external-storage/juce-retirement-native-container-editor-2026-12-05.tsv)
