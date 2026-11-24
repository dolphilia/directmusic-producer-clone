# UIF-08-22　Farm Demoの6種類の効果音とAll Stop

原版の図06〜12を目視し、Farm Demo実機資料は累計18/39点。Mac Releaseの両幅で6種類を順に単独再生し、自然終了後のAll Stopと無音を確認した。既存のScript Designer経由を根拠付きの近似として受け入れた。[照合結果](../../local/evidence/ui-fidelity/UIF-08-22/verification.json)

## 原版の表示と発音記録

O。464×285 pxの7図は、Cougar、Cow、Rooster、Sheep、Wolf、Alarm、All Stopの順に対象ボタンを押した後を示す。ポインターと光の下の通常色のボタンは、図から順に追える。押下している間の枠や再生中ずっと続く選択表示は、この静止画から判別できない。本文は、背景を止めた状態で各音を1回ずつ試したWASAPIループバックについて、対応する素材の正規化相関が各回で最大となり、収録の準備区間とAll Stop後が左右とも無音だったと記録する。今回の原版側の発音判定は本文を使用した。7図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` のバイト列と一致した。[原版の6種類の効果音](../../legacy/windows/docs/analysis/original-gui/ui-14-farm-demo-live.md#6種類の効果音) · [照合ハッシュ](../../local/evidence/ui-fidelity/UIF-08-22/reference/windows-reference.sha256)

## Macの操作とAll Stop

L。前ケースの配布版 `FarmGameProject` 21ファイルを幅ごとに複製し、同じReleaseの実行コードをmacOS 15.6.1の1280／900 ptで新規起動した。FarmMusicのRoutines一覧から対応する各行をアクセシビリティ操作で1回呼び、各Secondaryの自然終了と無音を待って次へ進んだ。Primaryは `No primary`、`PlayFlag` は `<Empty>` のままだった。1280 ptの最初のCougarは画面で青い行を確認し、アクセシビリティの選択表示は自然終了後にTabで一覧へ移って採取した。[1280 ptのCougar選択](../../local/evidence/ui-fidelity/UIF-08-22/wide-cougar-clicked.jpg) · [1280 ptのRooster試聴](../../local/evidence/ui-fidelity/UIF-08-22/wide-rooster-clicked.jpg)

L。最後のAlarmが自然終了した状態で `dmAllStop` を1回呼んだ。Core Audio callbackはその後も0.6秒以上、Secondary 0件・出力ピーク0を維持した。WAVもAll Stop採取時の収録時刻以降、両幅で左右とも全標本が0だった。Message Windowには6音とAll Stopが順に各1行あり、閉じても `dmAllStop` の選択が残った。[900 ptのAll Stop](../../local/evidence/ui-fidelity/UIF-08-22/narrow-all-stop-called.jpg) · [900 ptの呼び出し履歴](../../local/evidence/ui-fidelity/UIF-08-22/narrow-messages.txt) · [閉じた後の選択](../../local/evidence/ui-fidelity/UIF-08-22/narrow-restored.txt)

## PCMと入力ファイル

L・D。48 kHz／256 framesのCore Audioと、48 kHzの収録Mixを照合した。WAVには下表の順に6区間があり、音と音の間は両幅で0.5秒以上無音だった。配布版の6素材を48 kHzへ独立に線形補間し、発音時刻を合わせて照合すると、各区間で同名素材が左右とも最大で、正規化内積はいずれも0.9999を超えた。各音の最初と最後の非ゼロ標本で切り出したステレオPCMは両幅でバイト一致した。[1280 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-22/wide-farm-effects.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-22/narrow-farm-effects.wav) · [照合コード](../../local/evidence/ui-fidelity/UIF-08-22/verify.py)

| 呼び出し順 | Core AudioのWave出力 frames | 収録PCMの両端を切り出した frames |
| --- | ---: | ---: |
| Cougar | 70,427 | 67,003 |
| Cow | 69,517 | 62,677 |
| Rooster | 101,153 | 98,178 |
| Sheep | 55,847 | 50,843 |
| Wolf | 99,192 | 94,470 |
| Alarm | 70,235 | 67,673 |

両幅の通常終了後も各21ファイルのSHA-256と更新時刻は一致した。製品コードは前ケースと同じで、Debug／Releaseの構成・ビルド・CTestは各147件成功した。原版専用窓の押下表示、Windows録音との直接比較、音響録音・聴取は保留。背景再生中のAll Stopは後続のケースへ引き継ぐ。次は図17・18のBird単独とNight開始を照合する。[Debug CTest](../../local/evidence/ui-fidelity/UIF-08-22/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-22/ctest-release.log) · [計画書](../plans/macos-original-gui-refinement-plan.md)
