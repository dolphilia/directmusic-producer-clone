# UIF-05-39 Wave文書とSegment項目の反復周期

## 原版の観測

O。Windowsの48 kHzステレオ出力をループバックした記録では、始点17,600・終点33,010のWave文書が約349.5 msで反復し、同じWaveを参照する既存Clock Time項目と新規Music Time項目は、保存済みの22,008〜33,010を約249.5 msで反復した。既存項目のLoopをオフにした対照では反復が検出されず、元PCMの後半波形との相関は0.990だった。新規項目のPartが灰色の試行ではVariation 2、波形を選択した録音ではPChannel 1のVariation 1が赤くなった。前者の区間は原版でも周期比較から除かれた。原版WAVと中間ログはこのcheckoutにないため、本文の測定値と掲載4枚を根拠にした。[原版の測定と画像](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-document-loop.md#実際の再生音)

## macOS Release版との照合

L。UIF-05-38で保存したProjectを複製し、配布版SfxCow由来の44.1 kHz・16-bit・mono・63,868サンプルを使った。通常幅1280 ptと狭幅900 ptで、TreeからWaveと両Segmentを開き、Play From Startの前からアプリ内WAV Captureを実行した。新規項目はPChannel 1の波形を選択し、既存項目のLoopオフは各検証コピーのメモリ上だけで設定した。Wave文書ではZoom 1:64、緑と青の端点の間の黒い再生位置線を確認した。新規項目は選択中に赤い波形と赤い番号1、停止後に黒い番号1を確認した。選択中の行は原版が淡黄色で、Macはヘッダーが青い。[900 ptのWave文書](../../local/evidence/ui-fidelity/UIF-05-39/narrow-wave-playing.jpg) · [既存項目のLoopオフ](../../local/evidence/ui-fidelity/UIF-05-39/narrow-clock-off-loop.jpg) · [選択した新規項目の再生](../../local/evidence/ui-fidelity/UIF-05-39/narrow-music-active-playing.jpg) · [停止後](../../local/evidence/ui-fidelity/UIF-05-39/narrow-music-stopped.jpg)

L。Core Audio callback内の出力を48 kHz・16-bit・ステレオでWAVに収録した。保存ファイルからPCMとループ値を独立に読み、元PCMの冒頭で発音位置を揃えた。左右ごとに発音開始後0.550〜0.650秒を1周後・2周後で検索し、元PCMの0.985〜1.085秒とも照合した。両幅と左右で次の結果を得た。[Wave文書のWAV](../../local/evidence/ui-fidelity/UIF-05-39/main-wave.wav) · [Clock TimeオンのWAV](../../local/evidence/ui-fidelity/UIF-05-39/main-clock-on.wav) · [Clock TimeオフのWAV](../../local/evidence/ui-fidelity/UIF-05-39/main-clock-off.wav) · [Music TimeのWAV](../../local/evidence/ui-fidelity/UIF-05-39/main-music-active.wav) · [両幅の測定値](../../local/evidence/ui-fidelity/UIF-05-39/verification.json)

| 条件 | WAVの実測間隔 | 反復の相関 | 元PCMの後半との相関 |
| --- | ---: | ---: | ---: |
| Wave文書、17,600〜33,010 | 16,774フレーム、349.458 ms | 1.0000 | 絶対値0.0432未満 |
| 既存Clock Time、Loopオン | 11,976フレーム、249.500 ms | 0.9981以上 | 絶対値0.0496未満 |
| 既存Clock Time、Loopオフ | 検出せず | 0.027未満 | 0.9990以上 |
| 新規Music Time、波形を選択 | 11,976フレーム、249.500 ms | 0.9981以上 | 絶対値0.0496未満 |

L。MacのAutoでは両幅ともPartの未選択・波形選択時にPChannel 1の番号1が赤くなった。この入力のWave PartはSequentialで、履歴を引き継ぐTrackフラグはオフ。未選択でTransportのWave Variationを手動で2にした対照では番号2が赤くなり、Variation 1だけに属するSfxCowの収録は全フレーム無音だった。900 ptの手動対照の初回はTransportがSfxCow.sgpのままだったため、Segment1の子ノードを開いて表示対象を確認し、再収録した。原版の未選択時の番号2は観測として保持し、Partのアクティブ状態が自動選択を決める条件は、表示マスクとPartのPlay設定を同じ入力で比較するケースへ引き継ぐ。[MacのAutoで未選択](../../local/evidence/ui-fidelity/UIF-05-39/main-music-inactive-playing.jpg) · [手動2の赤表示](../../local/evidence/ui-fidelity/UIF-05-39/narrow-music-inactive-manual2-confirmed-playing.jpg) · [手動2のWAV](../../local/evidence/ui-fidelity/UIF-05-39/narrow-music-inactive-manual2-confirmed.wav) · [原版のVariation発音追試](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-variation-audio.md)

L。初回収録は出力デバイスの切り替わりで中断した。再起動後は両幅で内蔵スピーカーへのCore Audio callbackを確認し、Waveフレームは347,975／428,756、ストリーム欠落は0件だった。外部出力のループバック録音と音響録音・聴取は未実施。両幅でLoopオフの一時編集を破棄し、PRO・WVP・両SGPのSHA-256が入力と一致した。Release CTest 145件成功。[アプリ内収録の中断記録](../../local/evidence/ui-fidelity/UIF-05-39/interrupted-monitor.json) · [保存ファイルの照合](../../local/evidence/ui-fidelity/UIF-05-39/input-check.log) · [CTest](../../local/evidence/ui-fidelity/UIF-05-39/ctest-release.log)

反復周期、Loopオフ時の後半波形、選択時の番号1を既存のReleaseで受入。Part未選択時のAuto Variationと選択行の配色差は、Wave TrackのVariation照合へ引き継ぐ。実装は変更していない。
