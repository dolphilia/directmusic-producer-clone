# 共用PropertiesのタブをAppKit面に移す

標準の共用Properties、ChordMap接続、AudioPathのタブから `juce::TabbedButtonBar` と専用 `LookAndFeel` を外した。通常と選択中のタブ、狭幅時の縮尺と一覧の配置、左右キーと本文へのフォーカスをアプリ側で扱う。既存のReskiaのタブ描画とAppKit一覧を使う。比較構成は従来のタブバーを使う。[実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

署名済みarm64展開候補 `45e0eaab132281088be68ef5bb38ac75df59f42c55355f7d7f8a5abae1d49a10`。ZIPは `957e1621128c74237d02a1470ab7a8d3e46f78162571733a9a2c8c8f2a242686`。標準160件と比較159件のCTestが通過した。標準製品で継承したJUCEメニューの参照元は `ProducerProperties.cpp` から消え、1翻訳単位になった。描画専用59オブジェクトのJUCEヘッダー参照は0件。標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[署名候補とリンク監査](../../local/juce-retirement-dec01/appkit-properties-tab-strip-signed.2Kv2Ft/) · [外付け保管台帳](../../local/external-storage/juce-retirement-properties-tab-strip-2026-12-04.tsv)

英語2×のTreeから開いたSegment Propertiesで、通常、押下、Loop、Info、BoundaryのAX、座標と7状態のタブ帯140,392画素が先行と全画素一致した。左右キーで選択したタブと、Tabで本文のStart at next markerへ進む順も一致した。日本語1×の320 ptで初回の面作成失敗から復旧した。MotifとDLSから開いたタブの切替を追加で確認した。[比較と保存](../../local/juce-retirement-dec01/appkit-properties-tab-strip-proof.lSsZ3U/comparison.txt) · [日英と他の入口](../../local/juce-retirement-dec01/appkit-properties-tab-strip-proof.lSsZ3U/)

InfoのSubjectを `Property tabs` に変更した保存SGPは先行と全バイト一致し、別起動で復元した。SHA-256は `cc70f357f68938ccd59f1352cb375dc967eea52d6a34ac6fec0888c96cb516b0`。共用Propertiesの画面試験は実機で設定可能な320〜410 ptの窓で行った。[保存と別起動](../../local/juce-retirement-dec01/appkit-properties-tab-strip-proof.lSsZ3U/candidate-tabs-save-en2/)
