# Wave配置のPropertiesと範囲の固定

2026-11-12（日本時間）。GUI-05CのWave項目にWave／Loop／Performance／Variationsを追加し、macOS arm64のReleaseで編集・保存・別起動を照合した。画面の根拠はDirectMusic Producer 5.3.0.900の同梱Help（D）。Clock Timeの入力はS3で作った8 kHz・16-bit mono・800 samplesのTone。Music TimeはそのコピーのWave Trackを切り替え、開始768・長さ154 ticksにした。[原版Helpの4タブ](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track.md#timeline-上の-wave-項目の-properties) · [S3の素材と保存値](reconstruction-gui-dls-wave-s3-2026-11-12.md)

## Releaseの操作

- TimelineでWaveを1件選んでF11を押し、Wave Track子窓で項目のPropertiesを開いた。WaveタブにTone、Start／End／Length、Source end／length、Offset Byとサンプル換算を表示した。End固定では逆順になるStartの入力をEscで取り消した。開始を0.500秒から0.520秒に変更すると終了0.600秒を保った。Length固定に切り替えて開始を0.540秒に変更すると終了は0.620秒。UndoとRedoで開始が0.520秒、0.540秒に切り替わった。End固定中にLengthを変更する経路でもEndを保ち、Startが移動した。
- Loopでは80〜229の終端を含む150 samplesを表示した。Lengthを固定して開始を90にすると終了は239。Loopをオフにして保存すると配置の端点は0／0になった。Undoでループを復元した。Performanceで音量を−3 dB、Fine Tuneを+1,200 centsにし、Variationsで2を外した。WaveタブでOffset Byを12,500（100 ns単位）に変更すると10 samplesと表示した。保存して別起動し、配置をダブルクリックして4タブの値を確認した。
- Music TimeではEndを922 ticksに固定してStartを768から800 ticksに変更し、Lengthを122 ticksにした。PerformanceのBelongs Toは768 ticksを保持した。別の回帰試験でBelongs Toを−24 ticksに編集し、`waih` の該当フィールドだけが変わることとUndo／Redoを確認した。[Wave項目ヘッダーのSDK資料](https://documentation.help/DirectMusic/dmusiowaveitemheader.htm) · [形式の回帰試験](../../tests/wave_playback_tests.cpp)
- 欠落参照の専用コピーでは、未選択のVariation 2に存在しないWave GUIDを割り当てた。通常起動後に配置を選び、Propertiesの `Open Wave` から `Referenced Wave is not owned by this Project` を確認した。警告を閉じると配置の開始0.500秒と操作対象が残った。入力5ファイルのSHA-256が照合前と一致した。[照合前のSHA-256](../../local/evidence/gui05c-wave-properties/missing-before.sha256)

## 保存値と音声

| Clock Timeの保存版 | 48 kHzの発音区間（開始を含み、終了を除く） |
| --- | --- |
| 編集前 | 24,000〜28,800 frames |
| End固定でStartを変更 | 24,960〜28,800 frames |
| Length固定でStartを変更 | 25,920〜29,760 frames |
| ループ無効 | 25,920〜29,760 frames |
| 音量・音程・Offset・ループ・Variationを保存後 | 25,920〜29,760 frames |

各WAVは48 kHz・96,000 frames。Wave区間の左右全サンプルをToneのPCMから独立計算し、5本ともint16誤差0だった。SGPを独立に読み、項目の時刻・長さ・offset・ループ・Variationと、参照GUIDおよび予約フィールドの保持を確認した。Tone.wvpは全バイト同一。別起動後にMacBook Proのスピーカーへ出力するCore Audio callbackでClock TimeのWave 3,840 frames、DLS 15,719 framesと自然終了を確認した。Music Timeの演奏ではWave 3,813 framesだった。[独立照合のスクリプト](../../local/evidence/gui05c-wave-properties/verify.py) · [照合結果](../../local/evidence/gui05c-wave-properties/verified.json) · [別起動後のCore Audio](../../local/evidence/gui05c-wave-properties/reopened-live.json) · [Music TimeのCore Audio](../../local/evidence/gui05c-wave-properties/music-live.json)

Debug／Release CTestは各137件、core ASan／UBSanは136件成功。Macでは項目をWave Track子窓内に表示し、ロックは編集時だけ保持する。Waveタブはtickまたは100 nsで編集し、Loopタブはsampleで編集してmsを併記する。Sourceの終端は元PCMの長さとOffsetから表示する。原版Helpにある時刻欄・参照先の選択、Treeからの配置は引き続き照合する。音響録音・聴取は未実施。[GUI-05Cの残作業](../plans/original-gui-fidelity-plan.md#gui-05cの次の区切りwave項目と参照配置)
