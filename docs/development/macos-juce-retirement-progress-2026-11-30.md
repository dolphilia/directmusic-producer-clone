# 書き出しとStylePlayerの進捗を専用NSViewに提示

2026-11-30。比較基準は展開候補 `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。試作の展開arm64実行ファイルは `ffb7c83a694eed5b734d8cee14f694382b023fa90fff83263e8102df1cc6910a`、アドホック署名ZIPは `914aaa89320d11039ed0a7a7ea400e6d1748f12d19c889d24b78fa41e248a790`。空の場所に展開し、`codesign --verify --deep --strict` を実行した。両候補で `PRODUCER_APPKIT_WINDOWS=1`、`PRODUCER_APPKIT_RESKIA_FRAME=1`、`PRODUCER_RESKIA_CONTROLS=1`、`PRODUCER_RESKIA_EDITORS=1`。試作は `PRODUCER_NATIVE_PROGRESS=1` を追加した。[先行候補の比較](macos-reskia-properties-integration-2026-11-29.md#書き出しと試聴の進捗)

進捗の枠、確定の塗り、未確定時のブロック、文字の組版と濃紺領域のクリップを固定Reskiaで描いた。試作の表示時は専用NSViewで提示し、旧 `Classic progress bars` の描画ログは先行候補にのみ出た。既存のUIホストが進捗値・時刻通知とアクセシビリティを提供する。旧構成の進捗描画と標準化用の切替は引き継ぐ。[進捗の描画](../../apps/desktop/src/appearance/ProgressPaint.cpp) · [アプリでの接続](../../apps/desktop/src/appearance/ProducerLook.cpp)

## 範囲WAVの確定進捗と取消し

`BandProject.pro`（`b761b6337575f75f3844743f14b20d5e6a7cae7491e7ce5bb71ad47dab0713b6`）、`Band Host.sgp`（`24e9dc2d01b2b2865e3d808b708f45963fca3308f3eaddb312a87655fe37c52c`）、UI設定（`8959abf45d4913f2abd34ca338539fa49a4fc158e1d2c5fda005148eb65ce594`）を日本語900 pt・Retina 2×で別々に複製した。Command＋Option＋Eで同じ0〜1,536,000 tickを指定し、macOS保存パネルで出力先を選んで開始した。`Exporting 4%` のフレームで、塗りの範囲、枠、中央のラベルの位置を確認した。進捗の448×48物理pxのうちRGB差は784画素、最大成分差115。Cancel Exportは両候補で画面座標 `(275, 166)` の106×24 ptで、実際にクリックして後処理完了、進捗欄が消えること、出力先にWAVと一時ファイルが残らないことを確認した。

同じ起動でもう一度開き、0〜3072 tickを出力した。両方の48 kHz・16 bit・2チャンネル・96,000フレームのWAVは `aa7a37c23a725fdf051d5dbe097c722569b846b08c9ee4b40e687206ae985deb` で一致した。Projectと参照ファイルの全ハッシュを維持した。実行中の48 kHz Core Audio診断のレンダー期限超過と外部コールバック欠落は各0件。StylePlayer音声の実機診断は以下に記録する。

## 未確定の準備と取消し

`Band Host.sgp` へ短い音符60万件を追加した比較素材（`0ab8772e8561d311a3e95d0511cd22749a6f29607a4c778f8a7118048c5f09c1`）でも同じ操作を行った。ScreenCaptureKitで実際の窓を採取した。両候補とも準備中の区間で濃紺のブロックが並び、個々の幅は20物理px、左端の間隔は40物理px。Cancel Exportをクリックした後にも各20種類の位置を観測し、取消し完了後に進捗欄が消えた。出力先は空で、入力のハッシュを維持した。[長い準備を作る素材と再現条件](macos-reskia-export-progress-backing-2026-11-29.md#未確定の準備中と取消し中)

## StylePlayerの試聴進捗

`StylePlayer Proof.pro`（`be606cecd0026c9bf5cd7f6e54f8a76ac9dfdf67a5a1980c26eaec138fdd472a`）と `Two Patterns.stp`（`d6a4e4684d2fad2e0857472540c3a7219b52fafff62533c38563624289bb88e1`）を含む独立コピーを、UI設定 `da0ab063d4e9fddd05afe23c3c8dbdad959b59205f800cfcbdcdaff0768bd7ce` で開いた。StylePlayerをメニューから開き、Play PreviewからStop Previewを押して閉じた。濃紺画素数は両方で開始前0、試聴中510、停止後0。48 kHzのCore Audioは試聴ピークが両方0.0213387、停止後の出力ブロックはピーク0。期限超過と外部コールバック欠落は各0件。Cancelで閉じて入力ハッシュを維持した。

共用組版に中央揃えを追加したため、同候補で日本語900 pt・2×の `EditPosition.sgp` をTreeから開いた。白鍵・黒鍵で7520 tickを維持し、ドラッグ確定・Esc、スクロール／ズーム、Undo／Redoを再実行した。編集後のSGPは移動 `9c839bff…`、削除 `2f0937e9…` で、先行試作と一致した。専用PNGと48 kHzの実機再生を採取し、期限超過・外部コールバック欠落は各0件。証拠は `native-progress-sequence-raised/`。[横Sequenceの保存値と手順](macos-juce-retirement-sequence-2026-11-30.md)

証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/` の `native-progress-preview/` と `native-progress-tests/`。後者の `progress-*-direct-checked/`、`stripe-*-direct-checked/`、`style-*-direct/compare/` に起動設定、入力ハッシュ、画像・実機ログ・保存結果を置いた。Reskia有効Releaseは全160 CTest、ReskiaなしのReleaseは全159 CTest成功。進捗テストは確定時の中点と未確定時のブロックを2×の画素で照合する。[台帳の「書き出し・StylePlayer進捗」](macos-reskia-remaining-rendering-inventory-2026-11-29.md#juce描画退役の依存追跡段階0)
