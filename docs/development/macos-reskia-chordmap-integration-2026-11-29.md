# 展開候補でのChordMapと和声鍵盤の統合試験

署名済みarm64展開候補の実行ファイルSHA-256は `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。同じ候補の通常・Reskia Release各159件のCTestと、描画面の強制失敗からの復帰を引き継いだ。英語1280 pt・2倍のAppKit窓を使い、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_APPKIT_RESKIA_FRAME` を旧方式で0、Reskiaで1にした。操作と採取結果は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-chordmap-integration.1moBye/`。[同じ候補の構築と復帰試験](macos-reskia-auxiliary-integration-2026-11-29.md#secondaryの枠数入力と12枠の操作)

## 節点・端子・仮線

WGUI-15-02の `EditMap.cdp` の別コピーを開いた。入力CDPのSHA-256は `a32143fc657d703e944b5533f44a83af3e9a6292fbe6ab2423ae015127d2859a`。1BMの使用中端子から空白へドラッグし、保持中の仮線と解放後の表示を採取した。次に2EMへ仮線を引いてマウスを保持したままEscを押し、仮線の消去と解放後を確認した。既に接続している2DMへの解放では重複警告を閉じた。空白から2EMを囲む範囲ドラッグも比較した。この4操作を各々保存したCDPは入力と全バイト一致した。

節点2EMを右に12 pt、下に15 pt移し、1BMの接続先を2DMから2EMに変更した。UndoとRedoをそれぞれ2回行い、各保存段階と別起動を照合した。独立RIFF読取で節点3の `mcxy` が `(120,138)` から `(132,153)`、接続先がID 2から3へ変わったことを確認した。Weight 37、固定の4／4拍と他の節点・接続・保存チャンクを保持し、両方式の変更済みCDPは全バイト一致した。SHA-256は `39129dcf9a2d735714a0497a5dc8f118b1eb7f854897a6712a681a1baa0e10f5`。F11のConnection Propertiesでは別起動後も37を表示し、Min／Max Beatsのスピンは無効だった。

両方式で節点・端子・接続PropertiesのAXの位置と値、および操作の結果は一致した。仮線・点線の周辺と背景には画素差があった。通常ログでルーラー、Palette、Signpost表、グラフ、節点と端子、仮線と選択表示のAppKitバッキングへの出力を確認した。証拠は `{direct,legacy}/{edit,reopened}/`、`verified-graph.json` と `pixels/*.json`。手順は `run-graph.zsh` と `graph-actions.zsh`、独立読取は `verify-graph.py`。[WGUI-15-02の試験素材と操作](wgui-15-02-2026-11-20.md)

## 和声鍵盤とInversion

`StylePlayer Proof.pro` の別コピーでC to Gの節点1GMを選んだ。Scale鍵盤のD♯をクリックするとScale Tonesは `AB5EB5` から `AB5EBD` に変わった。Undoでは入力CDPと全バイト一致し、Redoで保存後、別起動でD♯とScale Tonesを復元した。独立RIFF読取で節点2の第1 Layerが追加レコードを参照し、既存の音高レコードと他のLayer、Signpost、パレット、接続を保持したことを確認した。変更済みCDPは両方式で全バイト一致し、SHA-256は `6f32df4d4df29bcd8592e0af63ffa934b243c502d5ece2799ec062bf7dab6123`。

`SignPost Guide.sgp` の最初のChordでF11からChord Inversionへ進み、Level 1のNext inversionとLegal?の状態を照合した。Play inversionは48 kHzの実機Core Audioで両方式とも試聴サンプル100,825フレーム、非ゼロ89,299フレーム、ピーク約0.05219。停止後のピーク、レンダー期限超過・外部コールバック・ルーティングの欠落は0件だった。両鍵盤のReskiaからAppKitへの出力を通常ログで確認した。証拠は `harmony/harmony-{reskia,juce}/{edit,reopened}/` と `harmony/verified.json`。[先行の鍵盤・Inversion試験](macos-reskia-harmony-keyboard-2026-11-29.md)

別コピーでPaletteのLevel 2に移り、Chord鍵盤のD♯をクリックしてオンにした。鍵盤へフォーカスが移り、右・左とSpaceで同じ鍵をオフにできた。Undo 2回後の保存CDPは入力と全バイト一致した。Chord InversionではLevel 2の無効なLegal?をクリックしてもチェックを維持し、Next inversionで操作可能になった。両方式で画面の値・矩形とフォーカスが一致した。証拠は `harmony/harmony-{reskia,juce}-palette/edit/` と `harmony/palette.zsh`。

## 変更した接続からの生成と別起動

接続先を変更した結果の別コピーで、2EMの空き端子から2CMへ接続して保存した。そのProjectを開き直し、PathProbeのSignpost行でCompose Chordsを押した。保存値をUndoすると入力SGPに全バイト一致し、Redoで生成版へ戻った。独立RIFF読取で、3072、6144、9216、12288 tickの計4和音に順にC、B、E、Cが入ったことを確認した。両方式の保存SGPは全バイト一致し、SHA-256は `c3e6fb3a92145f3d7aeddbdf14ffa1c60183596941c94a93c1baf6068b816bca`。他のTrackとProjectの参照も照合した。

保存後の別起動でPlay From Startを押すと、両方式で48 kHzの実機コールバック上のDLSが288,000フレーム生成し、12秒で自然終了した。終了時のピークと期限超過、外部コールバック・ルーティングの欠落は0件だった。別プロセスでProjectから0〜18,432 tickをオフライン出力した。48 kHz・16-bitステレオ・576,000フレームのWAVは両方式で全バイト一致し、SHA-256は `76e9c7864dae53058b391edc8d692e9aa80a9ce322539976187b3c07524f055f`。左PCMのゼロ交差から推定した基音は、6秒台で329.56 Hz、8秒台で261.55 Hzだった。証拠は `generation/{direct,legacy}/{link,edit,reopened,offline}/` と `generation/verified.json`、独立検査は `generation/verify.py`。

## Bandの初期表示

同じ候補でPChannel 10のRoomを含む `Band0.bnp` を開いた。素材のSHA-256は `73311fbd708904e387d503b410a4145701f3c407c3bb5e4f49cefc594bcba24c`。両方式のAX値と矩形は一致し、通常ログで表・枠とミキサー・ダウンロード鍵盤のReskiaからAppKitへの出力を確認した。証拠は `band-next/{direct,legacy}/baseline/`。ミキサーと鍵域の変更・保存・別起動は次の試験に引き継ぐ。[Bandの先行試験](macos-reskia-band-chord-map-2026-11-29.md#band)

## 候補別の通常描画

先行試験と合わせた67実行で描画名176種類を確認した。この範囲の通常時に観測した暗黙のJUCE描画・合成は0件だった。Timelineの位置線で採取した一時画像はReskiaで生成され、同じ実行で対応する描画がAppKitバッキングへ出力された。個々のログと描画先は `covered-routes.json` と `coverage.py`。アプリのソースに変更は加えていない。オンラインの物理画面はEV2785の1台で、倍率の異なる物理画面間の移動は引き続き未確認。
