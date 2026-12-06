# 標準構成のスクロール部品

2026-12-04（日本時間）。標準macOSで、範囲・ページ・矢印・ホイール・つまみのドラッグとアクセシビリティ値を製品側の `ScrollControl` に移した。Treeや文書フォームの共用可視範囲、TimelineとChordMapの位置は同じ部品で更新する。描画には既存のReskia面を使い、標準の配置とイベント配送にはJUCE Componentを使う。比較構成では従来のJUCE ScrollBarを使う。[範囲と入力](../../apps/desktop/src/appearance/ScrollControl.cpp) · [可視範囲](../../apps/desktop/src/appearance/NativeOutlineViewport.cpp) · [Reskiaへの接続](../../apps/desktop/src/appearance/NativeScrollbar.cpp)

ZIPのSHA-256は `e65bd8307415acca1f9634fe475c8270b81a7a8e0df91823a91af621a407ae54`、展開arm64実行ファイルは `8e91fcc48a72916c5395c6567bc2afad54406379faa0c970004e57187acc861b`。標準160件と比較159件のCTestが通過した。GUI試験で使った先行のパッケージ `6a27e730…` と今回保管したパッケージの展開実行ファイルは同一のSHA-256だった。同一実行コードのリンク監査で、標準製品オブジェクトの `ScrollBar` 直接生成は3から0翻訳単位になった。`Viewport` 直接生成と `Graphics` メソッドの直接参照は0翻訳単位、描画専用74オブジェクトのJUCEヘッダーは0件。リンクには `juce_graphics` 18、`juce_gui_basics` 5がある。[保管候補・CTest・リンク監査](../../local/juce-retirement-dec01/appkit-scroll-control-compatibility-signed.xaFnxG/) · [GUI試験の候補](../../local/juce-retirement-dec01/appkit-scroll-control-integration-signed.pgxpRT/sha256)

英語2×でTreeの4状態はそれぞれ265,512画素が先行 `1f96836d…` と一致し、横・縦移動の座標も一致した。日本語1×で行の開閉を確認した。ChordMapは横矢印24 pt、ページ送り460 pt、つまみ637 pt、縦矢印33 ptとつまみ82 ptを先行と同じ操作で得た。狭い窓とDetailsからの復帰も照合した。DLSでは日本語1×の狭い表示でWave選択・取消し、Tab、数値境界での復元を確認し、英語2×でPatch欄を462→326→462 ptに戻した。Output Statusは最右端827から0までとPChannel 32のMute解除、Secondaryは横の右端2553 ptと浮動時の縦130 ptまでを照合した。[Treeと画素](../../local/juce-retirement-dec01/appkit-scroll-control-integration-proof.qYFwWQ/tree/) · [ChordMap](../../local/juce-retirement-dec01/appkit-scroll-control-integration-proof.qYFwWQ/chord/) · [DLS](../../local/juce-retirement-dec01/appkit-scroll-control-integration-proof.qYFwWQ/dls/) · [ツールバー](../../local/juce-retirement-dec01/appkit-scroll-control-integration-proof.qYFwWQ/output/)

`Vertical Integration.pro` を2×で操作し、先行と候補の横・縦各2試行でスクロール24回とズーム14回がすべて画面へ反映した。すべての試行で48 kHz、1回のループ、Wave 24,000フレーム、非無音1,117,907フレームで自然終了した。外部コールバック欠落・描画試験中の期限超過・ルーティング欠落は0件だった。計時中は別候補のコンパイルを終了しており、縦ズームのp95は候補の2試行で先行を下回った。横のp95は両候補で試行間の幅がある。統合候補でも同じ操作列を照合する。[入力から画面反映までの計時と音声](../../local/juce-retirement-dec01/appkit-scroll-control-integration-proof.qYFwWQ/timing/comparison.json)

| 操作 | 先行p95（ms） | 候補p95（ms） |
| --- | ---: | ---: |
| 横スクロール | 66.9–67.0 | 65.5–70.0 |
| 横ズーム | 62.8–72.5 | 67.7–77.3 |
| 縦スクロール | 49.7–56.2 | 48.5–54.3 |
| 縦ズーム | 70.6–77.0 | 59.6–60.6 |

署名済み候補と試験資料をCT2000X8へ保管し、転送元と各ファイルのSHA-256、展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-scroll-control-2026-12-04.tsv)
