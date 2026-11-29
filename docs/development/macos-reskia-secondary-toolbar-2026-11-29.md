# Secondaryツールバーの枠数・番号と区切り

段階2で、固定／浮動時の枠数のラベルと枠、スロット番号の通常・ホバー・押下・フォーカス、行と列の区切りをReskia描画に接続した。スピン、候補一覧、開始ボタンは既存の共通部品を使う。値の変更、選択、試聴予約、個別停止は元の処理を使った。[Secondaryツールバー](../../apps/desktop/src/appearance/SecondaryToolbar.cpp) · [前回の試聴・Bookmarkの受入](reconstruction-gui-bookmarks-2026-11-12.md)

通常とReskia有効のarm64 Releaseを構築し、CTestは各159件成功。署名済み候補の実行ファイルSHA-256は `efedb5b9c85d818f812656e74219dca4a7c4e707b1b1e5cca50ad21f23e35714`。外部ディスクの `scratch/reskia-secondary-toolbar.1hxXNm/` にビルド、CTest、署名、候補・ソース・入力のハッシュを保存した。`local/evidence/gui04d/input/` の `Secondary Slots.pro` と同梱素材7ファイルを方式ごとに複製した。同じAppKit窓、英語・1280 pt・Retina 2倍で比較した。

## 操作と描画

1. 空の3枠と無効な開始ボタンを確認し、枠数を1回押して4にした。既存の `Prepared Cues` を呼び出すと、1枠目にCue A、2枠目にToolkitのChimeが入り、空の枠は無効のまま。1枠目の番号を押して保持中を撮影し、解放で試聴設定を開いた。Quick Responseへの変更をEscで取り消し、再び開いたときにAfter Prepare Timeを保持した。
2. Host再生中にCue Aを予約し、待機表示からクリックで取り消した。再予約とChimeの開始により両枠が演奏中となった。Cue Aにだけ停止を送るとChimeは演奏を続けた。Hostの停止後は両枠の演奏が終了した。状態は `waiting.json`、`waiting-cancelled.json`、`both.json`、`one-after-stop.json`、`stopped.json` に記録した。
3. 右グリップから浮動化すると、同じ縦の4枠と選択を表示した。両方式で浮動窓の位置と大きさは `(328,333,291,175)` pt。キャプションのダブルクリックで元の水平バーへ戻り、枠数を5にして終了した。別プロセスで5を復元した。Projectと子文書7ファイルは入力ハッシュを保持した。

固定時の枠数欄の縁80画素と、枠数側・スロット側の区切り各160画素は一致した。数字の輪郭に差がある。通常のReskia側では、枠数ラベル、番号とフォーカス、枠と区切りのCPUラスタをログで確認した。証拠は `cues-{juce,reskia}/edit/` と `reopened/`、`pixels.json`。通常のポインターとキーは `cues.zsh`、Bookmarkのマウス照合と候補のアクセシビリティ値も採取した。

## 音声

実機Core Audioは48 kHz・512フレーム。初回の予約を取り消すまでWave出力は0、その後はCue AのWaveとChimeのDLSを同時に確認した。個別停止までのWaveは両方式とも48,000フレーム、停止までのDLSは操作間隔に応じて114,688と120,320フレーム。両方式ともレンダー期限超過と外部コールバック欠落は0件だった。`verified-cues.json` を参照する。

別プロセスでProjectを開き、Cue Aを選択してExport Audioから0〜30,720 tickをオフライン書き出しした。Waveの参照解決にはProject全体を開いた。48 kHz・16-bitステレオPCMは960,000フレーム、ピーク3,878で、両方式のWAVは全バイト一致した。SHA-256は `ffcec9b994066538215185843d2c50180e42819ffa27659ac55bd2a7c9a844da`。`export-ui.zsh` と `offline/cue.wav` に手順と結果を残した。

枠数の直接編集時に使うJUCEのテキスト入力、試聴設定ダイアログ固有のラベル、スクロールが出る多数枠での比較、Bookmarkの作成・更新・削除の描画を次の確認に引き継ぐ。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
