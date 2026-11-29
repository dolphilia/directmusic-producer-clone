# Containerの一覧とToolGraphの割当表

段階3で、Containerの参照・埋め込み一覧とAdd/Remove Filesの各行、ToolGraphのグループ・パレットの行、割当セルと背景をReskia切替に接続した。Add/Remove Filesの共通枠とラベル、ToolGraphの列見出しには既存のクラシック部品を使った。行の選択、セルのクリック、列のドラッグ、文書の履歴は既存の処理を使う。[Container](../../apps/desktop/src/editors/ObjectGraphEditor.cpp) · [ToolGraph](../../apps/desktop/src/editors/ToolGraphEditor.cpp)

通常構成とReskia構成でarm64 Releaseを構築し、CTestは各159件成功。署名済み候補の実行ファイルSHA-256は `99834816ef9f63279eb61f22143b5420bf19da3e827fd9ee5b319f2065ad19e8`。英語・1280 pt・Retina 2倍のAppKit窓で切り替えた。試験ごとに `Container ToolGraph Proof.pro` と4子文書を複製した。外部ディスクの `scratch/reskia-container-toolgraph.BXTGdg/` に候補と入力のハッシュ、操作スクリプト、画像・ログ、保存値を記録した。[試験素材](../../local/evidence/r6-container-toolgraph/gui/)

## Container

TreeからShowcaseを開き、既存のStartの外部参照とInstrumentBankの埋め込みを表示した。Add/Remove FilesでVelocity OrderをReference Runtimeに追加し、Resetで初期状態に戻した。次に追加をCancelし、本文の一覧に増えた参照が現れないことを確認した。再び追加してOKで確定し、Save File、Undo、Redoの各段階をファイルに保存した。別起動でVelocity Orderの参照が復元された。

参照を追加した両方式の `Showcase.cop` は全バイト一致した。Undo後は入力と一致し、Redoで追加時のバイト列に戻った。RIFFから既存の2オブジェクトが保持され、追加した参照のファイル名・GUIDがVelocity Orderを指すことを確認した。[従来の参照・埋め込みと音声](reconstruction-gui-container-2026-11-12.md)

## ToolGraph

Velocity Orderを開き、初期のAll PChannelsの割当を持つ0.50のToolをクリックしてOffにした。保存、Undo、Redoと別起動でOn／Offを照合した。次に0.63のToolの列見出しを左にドラッグし、先頭へ移動した。その状態で保存、Undo、Redoし、別起動で0.63のToolが先頭、PChannel 1がOn、0.50のToolがOffであることを照合した。0.50と0.63のゲインおよび個別の割当値をRIFFから読み出し、順序とOffビットを確認した。[既存の割当・列順と音声の基準](reconstruction-gui-toolgraph-2026-11-12.md)

対応する描画方式の操作ごとの `.cop` と `.tgp` は全バイト一致した。Projectの子ファイル更新日時を除く参照情報と、比較対象外の子文書も一致した。抽出したToolGraphのセル枠・オンとオフの色面・見出しの罫線とContainerのダイアログの行背景に画素差はなく、Containerの文字の輪郭に差を記録した。通常ログで対象のReskia CPUラスタを確認した。証拠は `verified.json`、`pixels.json`、`graphs-{juce,reskia}/` と `graphs-{juce,reskia}-tool/`。

埋め込みContainer、参照Propertiesの入力・選択、空のToolGraph、複数チャンネルのPartial、スクロール、演奏のケースを台帳に残す。今回の比較は独立ToolGraphの保存と操作。演奏に結び付いたToolGraphとContainerの音声は従来記録を比較基準として引き継ぐ。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
