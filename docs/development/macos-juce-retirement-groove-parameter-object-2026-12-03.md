# Groove LevelとParameter Object

Groove Levelのグループ枠、見出しと数値欄の枠をReskia、レベル・範囲の入力をAppKitへ移した。Parameter Control TrackのObjectタブでは、Echo／Waves ReverbのObjectとPChannelsのラベル・値・枠をReskiaで描くよう変更した。[実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

署名済み展開アプリのarm64実行ファイルのSHA-256は `ddbd42249148d222349ff5de8a86135355a132a10c905f9fed4589a44dc8ab4f`、ZIPは `2ae57e1347341a7679d800099f7896470371dcf451ddb7b7610a35f3621cfcef`。標準160件と比較159件のCTestが通過し、保管先の署名とファイルを照合した。[保管台帳](../../local/external-storage/juce-retirement-groove-parameter-object-2026-12-03.tsv)

- `S4 Integration.pro` の `Embedded.sgp` でGroove Level 80を開いた。英語2×・日本語1×で65のEsc、範囲のスピン0→1、レベル81のTab確定、Repeat Patternの表示、Undo／Redoと別起動を照合した。独立RIFF検査で `cmnd` のレベル80→81と格納範囲0→2だけが変更された。保存SGPのSHA-256 `16d44bc31ed2e598a197f4d4129f22ae4971e41a24bf872f727bae761f52b9e6` は先行と一致した。英語で診断PNG、日本語で初回復旧を確認した。
- `Case.pro` の `SfxAlarm.sgp` のParameter Control TrackからObjectを開き、日英でEcho1とPChannel 11を表示した。診断PNGと日本語1×の初回復旧を確認し、Project一式の保存バイトを保持した。Waves Reverbは同じ描画処理を通る。画面確認はEcho1で行った。
- Grooveの保存後の範囲WAVは0〜6144 tick、192,000フレームで、先行と新のSHA-256は `bf04ac8c0e183243478bdfdecaa0195b90b5d3b1bcc0c35bd82300534847aceb`。48 kHzのCore Audio callbackでは両方とも384,000 DLSフレーム、1,590,287非零フレームで自然終了し、終了時ピーク、callback欠落、期限超過、ルーティング欠落は各0。音響録音と聴取は未実施。
