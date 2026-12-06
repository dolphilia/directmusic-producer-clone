# Project Treeのドラッグ終了窓

Project Treeの行を離したあとの終了像をAppKitの一時パネルへ移した。Reskiaの行描画、保持中のドロップ判定、Escと対象外解放で戻る位置を引き継いだ。終了像を作るためのJUCE peerとコンポーネントのアニメーションを外した。[終了処理](../../apps/desktop/src/appearance/ReskiaDragImage.cpp) · [AppKit側の提示](../../apps/desktop/src/appearance/NativeDragPreview_mac.mm)

署名済み展開アプリのarm64実行ファイルのSHA-256は `1e3e4c9d031b37151aae14bf9da85382c2e7c1f6f32cf3acd0080acb39bdcf77`、ZIPは `969f20abd82d4b9569b02bf7f76a4166c09796968c77e82ecfd3d0de5dadde39`。標準160件と比較159件のCTestが通過した。保管先の署名とファイルを照合した。[保管台帳](../../local/external-storage/juce-retirement-tree-drag-dismissal-2026-12-03.tsv)

`Windows Focus Baseline.pro` でDenseStripsをドラッグし、英語2×と日本語1×でEscと対象外での解放を試した。保持中は134×16 pt。終了像は6〜7座標を経てTree側へ移動し、採取した最後の透明度は0〜0.004だった。日本語で初回描画失敗からの復旧、英語でフォルダー移動・取消し・Option複製も確認した。

浮動Project Treeから `Layer Study.pro` のChimeを許可レーンへ配置した。Escでは移動先に配置されず、確定時は終了窓が `(651,236)` ptに留まり、透明度1から0.00275までの過程を計測した。Undo／Redo・保存・別起動を照合した。先行と一致するSGPのSHA-256は `65fe79ddcf30122c9d4a58749e78aaeff72f89180f4d71589114d5b465b7b6bd`、0〜6144 tickの範囲WAVは `5bb63fce02df4fe5c1734c0a2217658bbbc9e885e1c5efe9e417b52017aadd16`。
