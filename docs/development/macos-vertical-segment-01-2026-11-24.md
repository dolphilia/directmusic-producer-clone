# VSEG-01 縦型Segmentの表示切り替えと再生

2026-11-24（日本時間）。既存のSegmentウィンドウに縦型を追加した。Standard Toolbarの `Vertical` とViewメニューから切り替え、`Keyboard Follow`／`Page Turn` を選ぶ。左の縦ルーラー、下端の鍵盤・ヘッダー、横に並ぶSequenceとその横のCCを、現行のTimelineの部品・色で描く。音楽時間、文書、選択、Transportは同じ `Timeline` に属する。[計画](../plans/macos-vertical-segment-plan.md) · [着手時の基準](macos-vertical-segment-00-2026-11-24.md)

## 通常Releaseで照合した範囲

- 専用のarm64 Releaseを構成済みの外部ディスクでビルドし、CTest 157件が成功。起動した候補は `local/evidence/vertical-segment/VSEG-01/Verified.app` に複製した。実行ファイルSHA-256は `995b46c1f981758141e904ba60b6a22ad614cb8d32dd34c9679eb5deb83d750a`。
- VSEG-00の `Vertical Playback.pro` をケースごとに複製した。1280／900 ptの縦型で、実際のツールバーとフォーカスを通して先頭再生、鍵盤追従からページ送り、鍵盤追従への復帰、横型への切り替えと縦型への復帰、Panicを操作した。横型の着手時Releaseでも同じProjectを先頭から再生し、ズームを上げて右端で次の表示範囲が開くことを確認した。
- 1280 ptでは、鍵盤追従の表示基準と描画用のTransport tickが246で一致した。ページ送り中は表示基準が71のまま赤い線が上へ進み、次のページで表示基準が4,610 tickへ進んだ。900 ptでは表示基準248から4,524 tickへ進んだ。両幅とも方式の切り替えと横型への復帰で演奏run 1と編集カーソル0を保ち、再生中の発音数が0にならず停止後は出力peakが0になった。描画用tickと診断で採取した最新のCore Audio位置には、画面更新とcallbackの周期に応じた差がある。
- 48 kHzの内蔵出力callbackで非ゼロフレームを横型1280 ptで310,269、縦型1280 ptで307,197、縦型900 ptで295,421確認した。各回はGUI操作後に停止した時刻が異なるため、発音順・時刻は個別の演奏イベントで比較する。音響録音・聴取と物理MIDIは未検証。

1280 ptで横型と縦型を先頭から自然終了まで演奏収録した。縦型の収録中に鍵盤追従からページ送りへ切り替え、送りを確認してから鍵盤追従へ戻した。両方とも有限ループ1回で、演奏SMFは全バイト一致した。独立したSMF読取で、0 tickのC4・E4・C3、長音C3のNote Off 7,680 ticks、送りと折り返しを含むNote On／Off 90イベント、終端33,792 ticksを確認した。SHA-256は `3fccb2d39180f18eea588d03a24e54e0fc801e1e95f5882f6e89d0806fd666cd`。

`local/evidence/vertical-segment/VSEG-01/` から、実際の画面、操作スクリプト `verify-playback.py` と `verify-midi.py`、各幅の `samples.jsonl`、演奏SMF、独立照合の `midi-comparison.json`、起動・ビルド・CTestのログを参照できる。

## トラック編集を追加した候補での再試験

通常Releaseの `VSEG-05/AfterCues.app`（実行ファイルSHA-256 `0227399729122be82ad601b717ed532ab803c618bb5d450d268d83769092131b`）で同じ素材を使った。1280／900 ptとも、鍵盤追従の表示開始tickと描画の演奏tickが一致し、再生中にページ送りと横型へ切り替えても同じTransport runが続いた。スクリーンショットの赤色を検査したところ、両幅とも鍵盤追従の譜面には赤い再生線がなく、ページ送りではルーラーと列を横切る線を確認した。1280 ptで両方式を切り替えながら自然終了まで再生したSMFは、採取済み横型のSMFと全バイト一致した。48 kHzのCore Audio callbackの非ゼロ出力も再確認した。音響録音・聴取、物理MIDIは未実施。

VSEG-01のケース領域に `after-cues-vertical-1280/`、`after-cues-vertical-900/`、`midi-after-cues-vertical/` の画面・診断・SMF、`after-cues-red-lines.log` と `red-line.swift` を追加した。候補のCMake ReleaseビルドとCTest 157件成功の記録はVSEG-05の `final-build.log`、`final-ctest.log` にある。

同じ候補の900 ptで、派生素材 `Vertical Start.pro` を使用した。`Play From Start` は保存済みStartの1,536 tick（1.000秒）、縦ルーラーで4,608 tickを選んだ後の `Play` は4,608 tick（3.000秒）から鳴った。内蔵出力の診断で `Offset − Elapsed` がそれぞれ1.000／3.000秒、編集カーソルは入力したtick、鍵盤追従の表示開始tickは描画の演奏tickと一致した。素材・操作・診断は `start-input/`、`make-start.cpp`、`verify-start.py`、`start-900/` にある。

## カウントインと2つのSegmentウィンドウ

1280 ptの通常Release `VSEG-02/Ruler.app` で、比較用Segmentとトラックを持たないSegmentを同居させた `Playback Windows.pro` を開いた。1小節のAll Playbackを設定し、ページ送りで先頭から再生した。カウントイン中、Core Audioではクリックの非ゼロ出力があり、演奏tickは0、赤い再生線は表示されなかった。カウントが終わると演奏位置と線が進んだ。縦スクロールバーで後方を見てから、ルーラー下の `Follow` で演奏位置に復帰した。

Project Treeから空の `01 Empty` を開き、既存のAdd New Tracksを取り消した。そのウィンドウを縦型に切り替えても、診断の演奏元は `00 Sounding`、演奏runは1のまま進み、空のウィンドウには演奏位置が現れなかった。空の縦型でズームし、ページ送りを選び、子ウィンドウの復元／最大化を操作した。Windowメニューで `00 Sounding` に戻ると同じ演奏runの線が再び見えた。停止・別起動後、空のウィンドウの縦型・ページ送り・ズーム76.25を再確認した。両SGPのバイト列は操作前後で一致した。

`multi.cpp` と `multi-input/` に素材、`verify-multi.py` と `gui-window.swift` に操作、`multi-1280/` と `multi.log` に画面・GUI／Core Audio診断がある。候補とCTestの記録は [VSEG-02](macos-vertical-segment-02-2026-11-24.md)。音響録音・聴取と物理MIDIは未実施。
