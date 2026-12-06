# Project Treeの外縁・グリップと分割線

2026-12-03（日本時間）。ドックと浮動Treeの外縁、ドック用のグリップ、幅調整の分割線とキーボードフォーカス枠をReskiaの専用面へ移した。ホストはTreeの位置、幅のAX値とマウス・キー操作を扱う。[外縁と浮動Tree](../../apps/desktop/src/Main.cpp)

先行候補は `42fdf824f844894375f6b5f750d7fafe5a085f9b67cb202a4b8d869bf8f351f8`。新規展開・署名を確認したarm64実行ファイルは `de8feda1c6691e4a84a65fc75d263649e9115060a933c01c3dcc45f6aac5911e`、ZIPは `15a344049d0f9dcfcff552c0f647aa7a6bce71b2f1f725682f39a274b631bb2b`。標準160件と互換159件のCTestが通過した。[候補のハッシュ](../../local/juce-retirement-dec01/project-tree-frame-order-signed.7VNMgT/sha256) · [標準CTest](../../local/juce-retirement-dec01/project-tree-frame-order-signed.7VNMgT/release-ctest.log) · [互換CTest](../../local/juce-retirement-dec01/project-tree-frame-order-signed.7VNMgT/compat-ctest.log)

`Windows Focus Baseline.pro` の分割線にフォーカスを移し、右矢印で幅184→192 pt、左矢印で184 ptに戻した。Treeの行をクリックして分割線のフォーカス枠が消えることを確認した。日英1×／2×、初回サーフェス障害の後の幅調整、診断PNG、浮動化・開閉と右への再ドックを照合した。再ドック試行のProjectは素材と全バイト一致した。[英語2×と診断PNG](../../local/juce-retirement-dec01/project-tree-frame-proof.dhleOZ/order-frame-en2/) · [日本語1×](../../local/juce-retirement-dec01/project-tree-frame-proof.dhleOZ/order-frame-ja1/) · [日本語2×](../../local/juce-retirement-dec01/project-tree-frame-proof.dhleOZ/order-frame-ja2/) · [初回障害](../../local/juce-retirement-dec01/project-tree-frame-proof.dhleOZ/order-frame-fault-en1/) · [浮動Tree](../../local/juce-retirement-dec01/project-tree-frame-proof.dhleOZ/order-floating-frame-en2/) · [右ドック](../../local/juce-retirement-dec01/project-tree-frame-proof.dhleOZ/redock/tree-reskia-order-native/edit/)

試作でグリップと外縁が接する1 ptの行の色が変わった。外縁を前面へ配置し直し、最終候補で左右の外縁各2,764画素、グリップ2,752画素、分割線のフォーカス22,112画素、浮動上辺696画素と左辺1,116画素、右ドック上辺788画素が先行候補と一致した。[最終候補の画素差](../../local/juce-retirement-dec01/project-tree-frame-proof.dhleOZ/signed-ordered-frame-pixels.txt)

署名済み候補257ファイルと検証資料648ファイルをCT2000X8へ保管し、転送元とハッシュを照合した。[保管台帳](../../local/external-storage/juce-retirement-project-tree-frame-2026-12-03.tsv)
