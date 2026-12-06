# 浮動ContainerのDesign・Runtime・Cache本文

浮動Container PropertiesのDesign・Runtime・Cacheで、文書名、格納先、別名の見出し、実行時の所属、キャッシュ説明をReskiaで描く。キャッシュ保持のチェックは共用のReskiaチェックを使う。各ラベルの既存のAX情報と三つのタブ、選択できる別名、リンクのパス欄を維持した。本文のpeerは引き続き配置・入力を仲介する。[本文の実装](../../apps/desktop/src/editors/ObjectGraphEditor.cpp)

署名済みarm64展開候補のSHA-256は `81c04a0c15acb4edf9620b96fd55f0795a9eb7dd57a9c5ab6868bfbdb430f9bc`、ZIPは `3904c88b12bff3416fcef9a918d77ddfcdad5e0cd5cd24a664e75188a95c608a`。標準Release160件と比較159件のCTestが通過した。[候補とCTest](../../local/juce-retirement-dec01/appkit-container-reference-labels-signed.dyVkIa/)

`Script Audition Proof.pro` の `Runtime Set.cop` を使い、先行のAlias入力試験と同じ素材で、英語2×の埋め込み・リンクと日本語1×の埋め込みを確認した。各タブ、別名の読み取り、参照パス、キャッシュ保持のチェック、Undo／Redoと別起動を照合した。日本語1×では本文サーフェスの初回生成を失敗させ、復旧後も3タブとキャッシュ設定を操作できた。描画の追跡ログでは、先行で記録された共用ラベルのJUCE描画は今回の3試行で0件だった。[先行のAlias試験](macos-juce-retirement-container-alias-readout-2026-12-04.md) · [英語2×の埋め込み](../../local/juce-retirement-dec01/appkit-container-reference-labels-proof.4tyzCo/embedded-en2/) · [英語2×のリンク](../../local/juce-retirement-dec01/appkit-container-reference-labels-proof.4tyzCo/reference-en2/) · [日本語1×と復旧](../../local/juce-retirement-dec01/appkit-container-reference-labels-proof.4tyzCo/embedded-ja1/)

埋め込み版の日英の保存COPは先行と `e11345acede0d0dc3b3f350100c466bd13ede1f7faf62c491c90bbaef7c3a611` で一致した。リンク版も先行と `abd27be6152934a831e429bf80426a0f2d3899cd418768203ea1ab783f667bc3` で一致した。各試行のUndoは入力を、Redoは保存値を復元した。[埋め込み・リンクのRIFF基準](../../local/juce-retirement-dec01/appkit-container-alias-readout-proof.z1AOIZ/container-riff.json)

候補253件と検証資料187件をCT2000X8へ保管し、署名と各ファイルのハッシュを照合した。[保管台帳](../../local/external-storage/juce-retirement-container-reference-labels-2026-12-04.tsv)
