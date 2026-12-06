# 主窓を管理するMainからJUCEコンポーネント継承を撤去

2026-12-05、段階6b。標準構成の `Main` はAppKit主窓のコンテンツ寸法でレイアウトを更新し、JUCEの `Component` を継承しない。非同期のコマンドとフォーム完了は `Main` の弱参照と既存のProjectセッションを使う。編集入力用の共有ホストと独立子文書ごとのpeer、JUCEのキー割当は引き継ぐ。比較構成のMainはJUCEコンポーネントを使う。[MainとAppKit窓](../../apps/desktop/src/Main.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `0f3553f8e831864339bdaaae974141195a02fe5fc644e83a9e29797c592c5139` |
| 署名済みZIP | `049ef2ac2a538ac66256211bd2058afe5a401d23a40d75a6ad6fc0968fecfc6b` |

標準ReleaseのCTest全160件と比較構成の全159件が通過した。英語2×の共有・独立で2文書の移動とリサイズ、最小化・復元、Control＋Tab、Command＋E、F1のHelpと復帰を照合した。日本語1×の主窓で全画面、最小化、寸法の別起動復元を確認した。共有方式のStandardと独立方式のTransportを浮動・再ドックし、Sequenceの上下ボタンとつまみ、Muteの上下ボタンを両方式で再確認した。両方式の48 kHz再生では、停止後の最終ピーク、外部callback欠落、期限超過、ルーティング欠落が各0だった。[操作・画面・音声](../../local/juce-retirement-dec01/appkit-native-main-controller-proof.h65X3W/) · [候補とCTest](../../local/juce-retirement-dec01/appkit-native-main-controller-signed.P73gzE/)

独立方式では新規Segmentの長さ変更とSequenceトラック追加、StylePlayerの試聴・生成・保存・別起動を確認した。共有方式では未保存文書の終了確認をEsc、閉じるボタン、Command＋Wで閉じ、最後に破棄して終了した。ピッチ用スクロールバーは両方式で下・上向きボタンにより57→58→57、つまみのドラッグで87.495となった。操作前・移動後・復元後の画面に両端の矢印とつまみが表示された。[新規Segment](../../local/juce-retirement-dec01/appkit-native-main-controller-proof.h65X3W/new-segment-independent-en2/) · [StylePlayer](../../local/juce-retirement-dec01/appkit-native-main-controller-proof.h65X3W/style-compose-independent-en2/) · [終了確認](../../local/juce-retirement-dec01/appkit-native-main-controller-proof.h65X3W/save-single-shared-en2/) · [スクロールバーの画素](../../local/juce-retirement-dec01/appkit-native-main-controller-proof.h65X3W/rail-pixels.txt)

## Timelineの可視更新

`Vertical Integration.pro` の同じ横・縦表示と操作列を、先行 `571585d0…` と候補で比較した。独立方式の各方向・各候補を2回ずつ、試行順を入れ替えて計8回計測した。各試行でスクロール24回とズーム14回が反映し、48 kHzの外部callback欠落、期限超過、ルーティング欠落は各0件だった。[独立方式の操作と計時](../../local/juce-retirement-dec01/appkit-native-main-controller-independent-timing.oNozdC/comparison.json)

| 独立方式の入力から可視更新までのp95 | 先行2試行 | 候補2試行 |
| --- | ---: | ---: |
| 横スクロール | 47.042〜52.432 ms | 40.765〜47.653 ms |
| 横ズーム | 62.380〜67.880 ms | 55.702〜60.602 ms |
| 縦スクロール | 41.817〜47.405 ms | 39.450〜55.266 ms |
| 縦ズーム | 44.796〜55.901 ms | 42.668〜49.765 ms |

共有方式でも計8試行の全操作が反映し、各試行の外部callback欠落、期限超過、ルーティング欠落は0件だった。縦スクロールとズームの試行差を統合候補で引き続き照合する。[共有方式の操作と計時](../../local/juce-retirement-dec01/appkit-native-main-controller-shared-timing.aTZwNs/comparison.json)

| 共有方式の入力から可視更新までのp95 | 先行2試行 | 候補2試行 |
| --- | ---: | ---: |
| 横スクロール | 42.829〜48.733 ms | 44.097〜47.516 ms |
| 横ズーム | 51.326〜57.453 ms | 52.820〜62.092 ms |
| 縦スクロール | 42.450〜45.689 ms | 39.123〜40.110 ms |
| 縦ズーム | 38.222〜42.033 ms | 39.258〜44.628 ms |

再リンクの実行コードは署名済み展開候補と一致した。描画専用140オブジェクトにJUCEヘッダー参照が0件、製品73オブジェクトに描画・組版・画像APIへの直接参照が0件だった。リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[リンク監査](../../local/juce-retirement-dec01/appkit-native-main-controller-signed.P73gzE/linkage/)

CT2000X8に保管した候補267件、操作記録690件、独立方式の計測959件、共有方式の計測966件のSHA-256を照合した。展開バンドルの署名も確認した。[候補と操作の保管台帳](../../local/external-storage/juce-retirement-native-main-controller-2026-12-05.tsv) · [計測の保管台帳](../../local/external-storage/juce-retirement-native-main-controller-timing-2026-12-05.tsv)
