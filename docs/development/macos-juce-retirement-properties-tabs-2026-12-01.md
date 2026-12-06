# 浮動Propertiesのタブ見出しと本文上端

2026-12-01（日本時間）。段階2の共通部品。`ProducerPropertyTabLook` がSegment、Motif、Wave、DLSのタブ情報を専用NSViewへ渡す。`PropertyFrame` と `SequenceRaster` がタブの文字、ベベル、押下色、フォーカス点線、オーバーフロー記号、本文との1 ptの境界をReskiaで描く。Wave項目とWave Trackでは、従来の重なる配置と中央揃えを使う。標準Releaseからタブと本文上端の旧描画を外した。タブ位置、切替、フォーカス、AXとオーバーフロー一覧の操作は既存の `TabbedButtonBar` が担う。本文の背景と側面・底辺、オーバーフロー一覧のウィンドウは後続の対象とする。[タブの接続](../../apps/desktop/src/appearance/ProducerLook.cpp) · [タブの描画](../../apps/desktop/src/appearance/PropertyFrame.cpp)

## 展開候補

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `474803e0014130b3a8f201552a33f9174007ca1c863a1f493af0a36d4c6c48e9` |
| アドホック署名済みZIP | `0c0097782b62752274ee86c3f283cd8a18bbbb01c5642da162a43bad947f7d5a` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

先行候補はSegment Lengthの `777f9fff…`。空の場所に展開した候補を `codesign --verify --deep --strict` で検証した。標準Releaseの全160件と比較構成の全159件のCTestが通過した。`PropertyFrame.cpp` のコンパイル依存にJUCEヘッダーは含まれない。画面試験は作業コピーを用い、音声機器列挙を省く診断用dylibを両候補に使った。[候補とハッシュ](../../local/juce-retirement-dec01/property-tabs-final/) · [標準CTest](../../local/juce-retirement-dec01/property-tabs-release-ctest.log) · [比較構成CTest](../../local/juce-retirement-dec01/property-tabs-compat-ctest.log) · [描画のコンパイル依存](../../local/juce-retirement-dec01/property-tabs-verified/property-frame-deps.log)

## 素材と操作

| 素材 | 入力のSHA-256 |
| --- | --- |
| `Start Length Proof.pro` | `1e606e0a1fc0083d823e0f39a9f1445b55add266bcb95c15b819166847c44204` |
| `Segment1.sgp` | `65f0ff1b8dccdb41a8c3e5e077643773d197407848331d4ac200d877ec890b32` |
| `Motif Workflows.pro` | `8475c2a9ed401bb46f7d69527601d530b3f9641391dc46c6917741ff60cb8378` |
| `Layer Study.pro` | `1376b92ed981b76329d191304ab1c3c6761573f7546da15fcf617497d826e567` |
| `S3 Study.pro` | `9ffee4cff5fbeac5b57e8e60c772f98826a62245b5c5bca040ba017b201b30c3` |

`Start Length Proof.pro` を開き、浮動Propertiesで5タブをクリックした。押下中と解放後の画面を採取し、LoopのRepeat欄、InfoのSubject欄、Boundaryの開始条件、Trackのグループ表示をAXで照合した。Treeの `Segment1` 内容ノードから開く4タブでは、右矢印でSegmentからLoop、Info、Boundaryに移り、Tabで本文の `Start at next marker` に移る。英語320 ptの通常画面で5タブの幅と位置が先行候補に一致した。日本語410 ptでは、セグメントタブが70→69 ptとなり、後続4タブの幅は一致した。日本語見出しの高さはReskiaの日本語フォントで先行候補に近い文字幅になるよう調整した。字形とアンチエイリアスには画素差がある。[先行候補の英語記録](../../local/juce-retirement-dec01/property-tabs-baseline-en/) · [先行候補の日本語記録](../../local/juce-retirement-dec01/property-tabs-baseline-ja/)

Motifは `accordion` をTreeで選び、Motif、Loop、Boundaryを切り替えた。右矢印でLoopとBoundaryを選び、Tabで本文に移動した。WaveはTimelineのWave項目とPartをそれぞれ選んでF11で開き、Wave／Loop／Performance／VariationsとTrack Group Assignment／Flags／Wave Track／Wave Partを切り替えた。DLSは `S3 Collection.dlp` の `C5 to E5` をTreeで選び、F11からRegionとSample/Playbackを開いた。タブ切替のみの試験では、元のSGP、STP、DLPと試験コピーの文書は全バイト一致した。

InfoのSubjectを `Property tabs` に編集し、Returnで確定して保存した。先行と新候補の保存SGPは全バイト一致し、SHA-256は `cc70f357f68938ccd59f1352cb375dc967eea52d6a34ac6fec0888c96cb516b0`。新候補を別起動し、同じタブと保存値を確認した。[保存SGPと別起動のAX](../../local/juce-retirement-dec01/property-tabs-final-save/)

## 診断と復旧

英語1280 ptと日本語900 ptで1×／2×のマウス操作と `--snapshot-properties` を照合した。2×の実機撮影と診断PNGで、タブの境界座標は一致した。画面と診断で同じタブ帯30,000画素のRGB差は最大11だった。移行候補の実行ログに旧タブ描画と旧本文上端の描画名は出なかった。[英語2×](../../local/juce-retirement-dec01/property-tabs-final-initial/) · [日本語2×](../../local/juce-retirement-dec01/property-tabs-final-ja/) · [英語1×](../../local/juce-retirement-dec01/property-tabs-final-1x-en/) · [日本語1×](../../local/juce-retirement-dec01/property-tabs-final-1x-ja/)

`PRODUCER_PROPERTY_TABS_SURFACE_FAILURE=initial` では、初回失敗時にAppKitの状態表示へ進み、その後でReskiaのタブが復旧した。`resize` では同じ画面を2×→1×→2×に切り替え、失敗時に前フレームを保持した。復帰後のタブ帯30,000画素は切替前と一致し、タブと本文のクリックを再確認した。画面設定は初期の2×へ戻した。[初回失敗のログ](../../local/juce-retirement-dec01/property-tabs-final-initial/runtime.log) · [倍率変更のログと復帰画像](../../local/juce-retirement-dec01/property-tabs-final-resize/) · [画面設定のログ](../../local/juce-retirement-dec01/property-tabs-final-scale.log)

## 残る照合

通常の最小幅でSegmentの見出し5件を表示できた。見切れとオーバーフロー候補の選択を実機で出せる素材または試験条件、倍率の異なる物理ディスプレイ間の移動、共用するContainerの参照タブとSegment Triggerモーダルの追試を引き継ぐ。アプリのGUIリンクの除去と残る移行用ホストは最終退役で検証する。
