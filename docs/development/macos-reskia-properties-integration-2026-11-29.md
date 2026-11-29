# 展開候補でのSegment Propertiesと共通部品の統合受入

先行の横Timeline試験で使ったarm64候補 `701168a749650ace75e47f9af02add4921ac7c811393e95685ee75422367b069` を引き継いだ。ZIPから展開したアプリの署名と実行ファイルのハッシュを再照合した。候補の元になったGitコミットは `d9ecc76d24957baf4ba44a608b47870a14746811`。候補のソース変更、両Release構成のCTest各159件、描画面の強制失敗と復帰の結果は先行記録を引き継ぐ。今回の証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-properties-integration.RfPiRD/`。[同じ展開候補の先行受入](macos-reskia-timeline-paint-cost-2026-11-29.md) · [移行計画](../plans/macos-reskia-remaining-rendering-plan.md)

## 「セグメント」タブ

GUI-02の `local/evidence/gui02-start-length/input/` を描画方式ごとに複製した。`Segment1.sgp` のSHA-256は `65f0ff1b8dccdb41a8c3e5e077643773d197407848331d4ac200d877ec890b32`。日本語・幅900 ptのAppKitメイン窓を使い、`PRODUCER_APPKIT_WINDOWS=1` を両方式に設定した。比較の切替は `PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_APPKIT_RESKIA_FRAME` をJUCEで0、Reskiaで1。Treeから `Segment1.sgp` を開き、Timelineの空白をクリックしてからF11を押し、「セグメント」タブを表示した。[初回の個別受入](macos-reskia-segment-properties-2026-11-29.md) · [タブの描画](../../apps/desktop/src/editors/ProducerProperties.cpp#L720)

同じEV2785上で2倍→等倍→2倍を往復し、Properties窓の矩形 `(507,155,410,410)` pt、タブ、時刻、上下スピンとチェックボックスの値・矩形を照合した。チャンネルごとの画素比較では、両倍率でページ背景、グループ枠の左右・下辺、Bar欄のベベル、上下スピン、チェック枠が両方式で一致した。見出し・文字の輪郭に画素差を観測した。倍率往復後のReskiaは比較したページの340800画素すべてが往復前と一致し、JUCE側の同じ領域の最大チャンネル差は2だった。画像・AX・ハッシュは `matrix-{legacy,direct}/edit/`、領域ごとの画素比較は `pixels/` と `*-roundtrip-content.json`。

等倍で無効な埋め込みAudioPathを押しても値は0のままだった。Barの上スピンは600 ms保持中の2を維持し、解放で1回増えて3になった。TabでBeatに移り、2を入力してEscで1に戻した。再入力してReturnで2を確定し、「メインの拍子を延長」をオンにした。2回のUndoでチェックとBeatを順に戻し、2回のRedoで復元した。操作中の対象部品のAX値・矩形は両方式で一致した。スピン保持中の1枚で、ReskiaのAX採取に窓題が含まれない試行があった。開始時刻やスピンの値・矩形はその試行でも一致した。

保存した `Segment1.sgp` は両方式で全バイト一致し、SHA-256は `77c5b7b39b73b8540612152fedd73f965b7a4556cdea4d36967435211980a97a`。RIFFを独立比較し、`segh` の開始tickが3072→6912、フラグが0→`0x02000000`、他の30リーフと `Segment2.sgp` は不変と確認した。Projectの差は参照更新時刻の8バイトだった。2倍へ戻して終了し、別プロセスでBar 3・Beat 2・延長オンと無効チェックを復元した。`properties.zsh`、`saved-riff.json`、`matrix-{legacy,direct}/reopened/` に再現手順と結果がある。

実機Core Audioの診断では、元の開始位置で内蔵出力48 kHz、ピーク0.0366204、初回非無音28157フレームを両方式で観測した。編集後は別起動して通常の「開始位置から再生」を実行し、60 BPMで6912 tick以降を進行して停止した。測定区間の非無音フレーム、期限超過、外部コールバック欠落、ルーティング欠落はいずれも0だった。元の3072〜6144 tickの範囲WAVは両方式とも192000フレームで、初回受入のWAVと同じSHA-256。編集後の6912〜13056 tickの範囲WAVは両方式で384000フレーム、全サンプル無音で全バイト一致した。音声の比較範囲はいずれも60 BPM区間。手順と結果は `audio.zsh`、`replay-edited.zsh`、`audio/` と `audio-report.json`。[素材の拍子・テンポ](reconstruction-gui-start-length-2026-11-11.md)

## 設定の表見出しとMIDI・再生設定

同じ候補・素材の未編集コピーを日本語900 pt・2倍のAppKit窓で開いた。Command＋コンマから「ショートカット」を表示し、列見出しの通常・ホバー・押下を比較してから最初の行を選択した。設定窓は `(188,167,614,338)` pt。割り当て・削除・既定に戻すの無効状態と各部のAX矩形が一致した。列見出し背景の比較領域3200画素は3状態すべてで両方式が一致し、Reskiaの背景と列の実際の描画先をAppKitバッキングとして記録した。

「オーディオ / MIDI」の「MIDI・再生設定...」を開き、Device Defaultの状態から44 kHzを押して解放した。下矢印で48 kHzへ移り、Otherをクリックした。Cancelして開き直すとDevice Defaultに戻った。MIDI/Performance Optionsの矩形は `(211,155,568,363)` ptで、採取した各状態のAXは両方式で一致した。ラジオの円と選択印を含む1872画素の最大RGB差は既定状態で16、押下と選択で32。クリック領域と選択結果を照合し、設定の変更を保存せずに閉じた。入力ファイルのハッシュを維持した。証拠は `controls-actions-{legacy,direct}/compare/`、`pixels/header-*.json`、`pixels/radio-*.json` と `settings-controls.zsh`。[表見出しとラジオの個別受入](macos-reskia-shared-headers-radio-2026-11-29.md)

## CCの開閉と水平ズーム

日本語900 ptの同じ展開候補で `Capture Notes.sgp` を両方式で開いた。入力SHA-256は `be602a8e33c58fd70a12b9d8221a8e984fabeebc3cd65983109c8cd115ab6fe2`。2倍でPChannel 1のCC開閉ボタンを押して解放し、開いた状態で等倍に切り替えた。等倍で拡大を押下・解放し、0.375→0.46875に変化した。縮小で0.375へ戻し、CCを閉じて2倍に戻した。表示左端と編集カーソルは0 tick。展開と折りたたみの両状態で、倍率切替前後のAXが一致した。

2倍の通常・押下中・展開後・折りたたみ後の開閉ボタンは、各1088画素が両方式で一致した。等倍のズームボタンの背景には、押下中の289画素中173画素、最大22のRGB差があった。ボタンの矩形、反応する位置、操作結果は一致した。Reskiaの通常ログに開閉・ズームのAppKitバッキングへの描画を記録した。閉じる際の確認でNoを選び、入力ハッシュを保持して終了した。画面と採取した値は `disclosure-{legacy,direct}/compare/`、画素比較は `pixels/disclosure-*.json` と `pixels/zoom-*.json`、手順は `disclosure.zsh`。[開閉・ズームの個別受入](macos-reskia-disclosure-zoom-2026-11-29.md)

## 書き出しと試聴の進捗

`BandProject.pro` と負荷用複製を日本語900 pt・2倍で別々に開いた。Command＋Option＋Eから0〜1536000 tick・48 kHzの書き出しを開始し、確定進捗の伸びとCancel Exportの押下を確認した。取消し完了後にWAVと一時ファイルは残らず、0〜3072 tickの再書き出しは両方式で全バイト一致した。出力は48 kHz・16-bitステレオ96000フレーム、SHA-256は先行試験と同じ `aa7a37c23a725fdf051d5dbe097c722569b846b08c9ee4b40e687206ae985deb`。

負荷用素材では準備区間を採取し、Cancel Exportの前の `Preparing audio...` と押下後の `Cancelling...` を両方式で確認した。取消し後の画面にReskiaで24、JUCEで34の未確定状態の更新を採取した。内側のブロックの幅20物理px、間隔40物理pxは一致した。完了後に進捗欄と出力・一時ファイルが残らず、入力のハッシュが一致した。どちらの書き出し試験もReskiaの通常ログでAppKitバッキングへの進捗描画を確認した。証拠は `progress/progress-accepted-*/`、`progress/stripe-accepted-*/`、`progress/stripe-analysis.json`、`progress/stripe-*-ocr.txt` と `progress/retry.sha256`。[書き出しと未確定進捗の個別受入](macos-reskia-export-progress-backing-2026-11-29.md)

`StylePlayer Proof.pro` のStylePlayerでTwo Patternsを試聴し、Stop Previewで停止した。進捗欄の濃紺画素数は両方式で開始前0・試聴中510・停止後0だった。実機Core Audioは48 kHz、ピーク0.0213387で一致した。手動停止後の累積非無音フレーム数はReskia 96723、JUCE 100307で、停止後の出力ピークは両方式で0。期限超過と外部コールバック欠落も各0件だった。Cancel後に入力を保持した。Reskiaの進捗欄はAppKitバッキングに描かれた。手順・画像・ログは `style-preview.zsh`、`style-preview-{direct,legacy}/compare/`、画素数は `style-progress-pixels.json`。[StylePlayerの個別受入](macos-reskia-progress-bars-2026-11-29.md#styleplayerの試聴と停止)

## 同じ候補で確認した通常の経路

先行の通常9実行と、今回のSegment Propertiesの編集と復元、設定、CCの開閉、編集後の通常再生、範囲書き出し、負荷用書き出し、StylePlayerの8実行を合わせた。合計17実行で描画名101件を識別し、この範囲でログに現れた暗黙のJUCE描画・合成と分類できない描画ログ行は0件だった。各実行のログ・描画名・出力先を `covered-routes.json` に対応づけた。稼働中の物理ディスプレイはEV2785の1台で、異なる倍率の物理ディスプレイ間の移動は引き続き確認が必要。[描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
