# Tree分割線とトラック選択のAppKitカーソル

Treeの分割線と横Timelineのトラック選択カーソルを、共用 `AppKitCursor` に接続した。Reskiaの画像を原寸とホットスポットを保持して直接 `NSCursor` に渡す。既存の入力ホストがポインタの対象を更新した後、AppKitが対応するカーソルを示す。対象を離れると通常のカーソルへ戻る。[共用カーソル](../../apps/desktop/src/appearance/AppKitCursor_mac.mm) · [Tree](../../apps/desktop/src/Main.cpp) · [Timeline](../../apps/desktop/src/editors/Timeline.cpp)

署名済みarm64展開実行ファイルのSHA-256は `78aaec16c3333d2a596788fa86b582511a0640f06096def4391758986fd26af7`、ZIPは `24fdf35c6a61a873246534cca8700ffd8a92c8ea1f4e852dbcc2b17c36305154`。標準160件と比較159件のCTest、保管先のハッシュと署名を確認した。先行の実行ファイルは `c6b9639e…`。[保管台帳](../../local/external-storage/juce-retirement-static-appkit-cursors-2026-12-03.tsv)

`Windows Focus Baseline.pro` の英語2×と日本語1×で、カーソルあり・なしの同じ位置の画像を採取した。先行と新候補で各カーソルの画素範囲と変化画素数が一致した。英語2×ではTree分割線が2,461画素、トラック選択が1,271画素、日本語1×では618画素と280画素だった。通常矢印に戻った後の範囲と画素数も一致した。分割線を24 pt移動して戻し、トラックを選択した後もProject一式を保持した。[倍率別の画像と入力証拠](../../local/juce-retirement-dec01/appkit-static-cursor-proof.KLaUky/)
