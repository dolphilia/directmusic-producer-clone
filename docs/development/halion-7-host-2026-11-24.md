# HALion 7体験版のホスト接続試験

2026-11-24。macOS 15.6.1 arm64、HALion 7 VST3 7.5.10.1206、固定JUCE 9.0.5（`d60b7a78030661574a615b586d9325ba7a7fa7dd`）。MediaBayの試験にはNovel Pianoライブラリを使用した。Program Tableの切り替えには内蔵のInit Analog Synthも使った。

GUI付きホストにイベントバス番号の変更を適用し、Port Bの発音を後続試験で確認した。書き出しの先頭欠けも試験ビルドで回避した。[HALion 7の追加試験](halion-7-followup-2026-11-24.md)

## アプリ本体

- プラグイン対応の既存Releaseに、PChannel 0をHALion 7に割り当てた試験Projectを読み込んだ。再生すると、Core Audioコールバックから呼ばれたHALion 7内部の`memset`でNULLアクセスが起き、終了コード139になった。独立した試験ホストでも、Masterのステレオだけを有効にした構成で同じ異常終了を再現した。
- VST3は33出力バスを宣言した。内訳はMasterとOut 2〜32のステレオ32組、および6ch Surroundで計70ch。独立した試験ホストでは、全33バスを有効にし、Masterの2chを収録すると発音した。
- 既存Releaseの`PluginRack.cpp`だけを差し替えた試験ビルドを外部ディスクで作った。HALion 7 VST3に限って出力33バスを有効にし、内部バッファの上限を70chにした。同じProjectを別プロセスで開き、44.1 kHzのCore Audioコールバック、ピーク0.186702、停止後ピーク0、再演奏を確認した。製品ソースにはこの変更を取り込んでいない。
- 試験ビルドの48 kHz範囲WAVでは、Projectの最初の0.5秒にあるHALion音符が無音だった。独立した試験ホストでも、新規インスタンスをすぐオフライン処理すると無音になり、先に無音ブロックとメッセージ処理で待機した場合は発音した。準備完了の判定、実際の音響録音と聴取は未検証。

## VST3から操作できたこと

- HALion 7のエディターを開き、MediaBayにNovel Piano、Fairy Tale Piano、Scoring Pianoの3音色を確認した。JUCEの汎用プログラム一覧は、初期状態でも読み込み後でも1件の `MIDI Channel 1` を返した。MediaBay全件の取得や、未登録の音色を名前で任意スロットへ読み込む経路は確認できなかった。
- インスタンス全体のJUCE状態と、VST3の`Comp`・`Cont`を持つ全体プリセットを保存した。別プロセスにNovel Pianoを復元し、両形式から同一の24 bit PCMを得た。動作中の1インスタンスで状態全体を入れ替えると、未割当だったMIDI ch 2でFairy Tale Pianoが発音した。
- Program Tableの表示1番にNovel Piano、2番にInit Analog Synthを配置した。VST3パラメーター`S1 Program Change`（ID `4`）に正規化値`1/127`を送ると、A1の次のノートがAnalog Synthに変わった。別プロセスで切り替え後の状態を復元し、値0でNovel Pianoに戻した。表示3番の空欄に相当する`2/127`では無音になった。短い待機では切り替え前のPCMが出ることがあり、成功試験は変更後664ブロック、試験上の音声時間で約3.54秒後に次のノートを送った。この値から必要な待機時間の上限・下限は決められない。
- HALionの`Receive Prg Changes`を有効にした状態でも、JUCEの`MidiBuffer`に通常のMIDI Program Changeを入れる方法では、VST3の音色切り替えを確認できなかった。現行製品はプラグインルートでBank SelectとProgram Changeを除外する。アプリに音色選択を組み込む場合、検証できた操作はスロットごとのVST3パラメーター変更。
- 9,793パラメーターを取得した。MIDI CC7を0にすると消音した。`S1 Mute`でも消音し、`S1 Pan`を左端にするとピークが左0.263485・右0になった。同じインスタンスでA1とA2を独立に発音させ、A2はスロット1のMuteで発音し、スロット2のMuteで消音した。
- VST3のイベント入力はPort A〜Dの各16chを列挙した。固定JUCEのMIDIイベント変換はイベントバス0を指定する。試験用にイベントバス番号を変えた処理でも、B1に割り当てたAnalog Synthの独立発音までは確認できなかった。C/D、全64スロット、補助音声バスを個別に収録する動作も未検証。現行製品の配線は1 PChannelにつき1インスタンスとMIDI ch 1。

Program Tableの先頭128枠がProgram Change番号に対応することと、スロットパラメーターをホストから操作できることは、Steinbergの公開仕様にも記載されている。[Program Table](https://www.steinberg.help/r/halion/7.5/ja/halion/topics/program_table/program_table_r.html?contentId=MzNGGBTiHo55SN0pEyq9vg) · [MIDI Controller](https://www.steinberg.help/r/halion/7.5/en/halion/topics/global_functions_and_settings/options_editor_midi_controller_section_r.html) · [オートメーションの設定](https://www.steinberg.help/r/halion/7.5/ja/halion/topics/automation/automation_setting_up_c.html?contentId=RSMMpwZ5JcD_Ch_wbkkQ3Q)

## Audio Unit

AUv2（`aumu hal4 Stbg`）は初回の検査で未検出だったが、同じセッションの再検査で`auval`に合格し、JUCEでも読み込めた。出力は33バス・70ch、公開パラメーターは1,473件、汎用プログラム一覧は0件だった。試験用にVST3の状態チャンクをAU自身の状態テンプレートに移し、独立ホストでNovel PianoとA2のFairy Tale Pianoを発音させた。AUの`S1 Program Change`でもAnalog Synthへ切り替わり、同条件のVST3と24 bit PCMが一致した。通常のMIDI Program Change 1はAUで無音とパラメーター表示値127を生じ、目的の2番への切り替えには使えなかった。この状態変換、AUの製品組み込み、フォーマット間の互換性は製品機能として未評価。

## 再現資料

`/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/halion-7-host-2026-11-24/` に試験のソース、取得した状態ファイル、WAV、JSONを保存した。ビルドは同ディスクの `build/halion-7-host-2026-11-24/`。試験ホストは`src/CMakeLists.txt`に`PRODUCER_JUCE`を渡して構成する。試験ビルドの作成手順は`src/build-product-probe.py`。

- `results/product/` の `Test.pro`、`current-exit.txt`、`adapted-callback.json`、`adapted.wav` に本体の比較結果を保存した。
- `results/settled-{base,param1,param2,param-return,midi1}.*` にProgram Tableの対照、切り替え、空欄、復帰と通常のMIDIイベントを保存した。試験ホストの出力は48 kHz、256フレーム処理、ステレオ24 bit WAV。
- `src/verify-results.py` で状態形式、Program Table、Mute、Pan、書き出しの先頭欠落、本体の停止と再演奏を照合した。比較WAVは`results/program-table-comparison.wav`で、Novel Piano、Init Analog Synth、Novel Pianoの順。
- `results/au/` と `results/auval-halion-7.log` にAUの検査結果、PCM、試験用状態ファイルを保存した。
- HALion Sonic 7で確認した範囲は別記録にある。[HALion Sonic 7とNovel Pianoのホスト接続試験](halion-sonic-novel-piano-2026-11-24.md)
