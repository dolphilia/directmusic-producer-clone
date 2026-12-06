# 共用ボタンと横・縦Timelineの統合計時

標準のダイアログとツールバーの共用ボタンから `juce::TextButton` を外した。押下とコマンドは既存のボタン入力を使い、Compose Chordsのアイコンを含む面はReskiaで描く。比較構成は旧ボタンを使う。HelpとProject Treeの共用ビューポートは、行上での縦横スクロールとスクロールバー矢印の距離を引き継ぐ。[共用ボタン](../../apps/desktop/src/appearance/ProducerLook.cpp) · [Project Treeのホイール確認](macos-juce-retirement-project-tree-outline-2026-12-04.md)

arm64署名済み実行ファイルは `afc0d19454958f5d19b1849fa4c5b138df839413d243bf0f493d9a2bcf6dae81`、ZIPは `f0bb1023d33c4e40085ef8a686cfb10dab9257f5510474b72a62e8b97492cb5e`。標準160件と比較159件のCTestが通過した。標準の製品オブジェクトで `TextButton` を生成する翻訳単位は10から9になった。標準リンクに `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[署名候補と監査](../../local/juce-retirement-dec01/appkit-shared-button-base-signed.Jq5ECe/) · [保管台帳](../../local/external-storage/juce-retirement-shared-button-base-2026-12-04.tsv)

日英のCompose Chordsの警告と起点ボタンへの復帰、AudioPathのコンテキストメニュー、Transportの通常・ホバー・押下・再生・停止を確認した。Patternの拍子入力で確定・取消しと履歴・保存・別起動を照合した。保存SGPは先行と同じ `b23c4440…` だった。[ボタン・Pattern・AudioPathの記録](../../local/juce-retirement-dec01/appkit-shared-button-base-proof.PTX3ud/)

EV2785の2×表示で、ビルドを停止して `Vertical Integration.pro` の同じ操作列を実行した。先行は `a676f664…`、各方向を候補ごとに2回ずつ試験した。全8試行でスクロール24操作とズーム14操作の画面反映を記録した。48 kHzの演奏は各試行で24,576 tickに達し、外部コールバック欠落・音声処理期限超過・ルーティング欠落は0件だった。[操作の画面反映と音声](../../local/juce-retirement-dec01/appkit-shared-button-base-proof.PTX3ud/timing/comparison.json)

| 入力から画面反映までのp95 | 先行（ms） | 今回（ms） |
| --- | ---: | ---: |
| 横スクロール | 76.035–78.668 | 65.897–76.036 |
| 横ズーム | 87.845–115.203 | 92.302–106.311 |
| 縦スクロール | 47.351–63.539 | 46.945–67.596 |
| 縦ズーム | 78.352–102.809 | 70.437–105.916 |

今回のズームでは、AppKitの受信から全体更新要求までのp95は0.112〜0.248 ms、描画開始から提示までは5.910〜7.202 msだった。提示から画面反映までのp95は横が60.314〜60.506 ms、縦が38.518〜51.616 msだった。縦ズームの入力から画面までの値には試行差が残った。集計時に同じMacの時間基準を取得し、採取済みの8試行に適用した。[更新と表示処理](../../local/juce-retirement-dec01/appkit-shared-button-base-proof.PTX3ud/timing/display-stages.json) · [AppKit受信](../../local/juce-retirement-dec01/appkit-shared-button-base-proof.PTX3ud/timing/event-receive.json)
