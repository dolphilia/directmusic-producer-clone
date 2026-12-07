# HALion 7の音色切り替えと書き出しの追加試験

2026-11-24。macOS 15.6.1 arm64、HALion 7 VST3 7.5.10.1206、JUCE 9.0.5。調査用の独立ホストと、既存Releaseの該当オブジェクトを差し替えた試験ビルドを使用した。[前回の接続試験](halion-7-host-2026-11-24.md)

## 音色切り替えと保持音

HALionのProgram TableにNovel PianoとFairy Tale Pianoを登録した。Fairy Tale Pianoをスロットから外して Program Table に保持し、オンデマンドと常時プリロードの状態を採取した。試験用VST3プリセットにだけ、`Receive Prg Changes`をオンにした同版の別インスタンスから取得したコントローラーのチャンクを両条件に合成した。両条件のプリロード設定はGUIで確認しており、音色選択の操作は公開パラメーター`S1 Program Change`を使用した。元の状態で番号表示だけ変わりPCMが切り替わらないケースも比較した。[Program Tableとプリロード](https://www.steinberg.help/r/halion/7.5/ja/halion/topics/program_table/program_table_r.html?contentId=MzNGGBTiHo55SN0pEyq9vg)

- 48 kHz、256フレーム。音色変更から最初のノートを0・8・16・32・64・128ブロック後に送り、各設定で2回ずつ別プロセスで試した。両条件とも0〜32ブロックではNovel PianoのPCM、64・128ブロックではFairy Tale PianoのPCMを得た。各1回の細分試験では40ブロック（実測約192 ms）で旧音色、48ブロック（実測約238〜242 ms）と56ブロックで新音色になった。64ブロックは音声時間341 ms、試験ホストの実測約319〜330 ms。常時プリロードの短縮効果と、一般化できる最低待機時間は確認できなかった。
- Init Analog SynthからNovel Pianoへ切り替え、押下中の低音とCC64で保持した低音を比較した。切り替えだけを行った対照とPCMが一致し、次の音符を加えた試験でも旧音の基本周波数を保ちながら新しいピアノ音が重なった。演奏位置を5秒に設定し、目的のパラメーターを適用してから再生した場合もNovel Pianoが鳴った。製品側でBandの履歴をたどって、途中再生時の音色を自動再構成する処理は未実装。

## 範囲WAVの先頭欠け

- 独立ホストでは、0〜4ブロックの予備処理、750 msの待機だけ、128ブロックの処理だけはいずれも冒頭ノートが無音だった。音声処理とメッセージ処理を交互に実行すると、16・64・128ブロックで発音した。128ブロックの再試験3回もすべて発音した。
- アプリ本体の試験ビルドでは、オフライン用HALionにメッセージループを返しながら無音64ブロックを処理してから、書き出し開始を通知した。2個のHALionと既定のGeneralUser GSを割り当てた同じProjectを使った。予備処理なしでは最初の2音が欠け、1秒位置のSF2音から出力された。この試行は書き出し後にHALion内部でSIGBUSも記録した。
- 予備処理ありでは別起動の2回とも冒頭のHALion音、後続パート、Core Audio再生・停止を確認した。48 kHzの最初の有信号はしきい値30 LSBで417フレーム、約8.7 ms。いずれも2秒、96,000フレームで、予備処理音はファイルに含めなかった。ライブラリをまたいで保証できる準備完了通知、処理の取消し、製品版への取り込みは未検証。

## 音色固有の操作と音色名

- Novel PianoのCharacter、Release Noise、Reverb Mixと、内蔵Init Analog SynthのFilter CutoffをGUIの`Assign to New Automation`で公開した。すべてホストから最小・最大に変更し、PCM差を確認した。Reverb Mixを100にして保存し、別起動後に表示値100と同一24 bit PCMを得た。フィルターはClassicのローパスで、10 Hzと22 kHzの左ピークが約0.0022と0.4591だった。
- CharacterとCutoffは別々の試験状態で同じパラメーターID `303169536` を使用した。IDだけに操作ラベルを結び付けると、別の状態では違うつまみを操作する。音色表や状態の変更後に、名前と現在値を読み直して対応を照合できる。[Steinbergのオートメーション割当](https://www.steinberg.help/r/halion/7.5/ja/halion/topics/automation/automation_setting_up_c.html)
- Program Tableに2音色が載る状態でも、JUCEの汎用一覧は`MIDI Channel 1`だけを返した。VST3コントローラーの`IUnitInfo`からは136ユニットと64プログラムリストを取得した。各リストは1項目で、名称は`MIDI Channel 1`〜`MIDI Channel 64`だった。`S1 Program Change`は全128値とも数字の0〜127を返した。アプリが保持する名前と番号の対応を、保存済みHALion状態と組にして扱う方法が取れる。MediaBay全件取得と、音色表の編集を自動で名前に反映する経路は未確認。[VST3のプログラムリスト](https://steinbergmedia.github.io/vst3_dev_portal/pages/Technical%2BDocumentation/Presets%2BProgram%2BLists/Index.html)

## 複数パート

- 独立ホストで1インスタンスにA1とA2のノートを同時に送り、MasterとOut 2を別々のステレオWAVに収録した。スロット1だけをミュートしてもOut 2の24 bit PCMは完全に一致した。スロット2のミュートではOut 2の浮動小数点ピークが100万分の1未満でMasterの出力は残った。
- 前回のイベントバス試作はJUCEのヘッドレス実装だけを差し替えており、GUI付きホストが使う実装には変更が届いていなかった。今回は両方を差し替え、VST3イベントに渡る実バス番号をログで確認した。チャンネル1の同じノートをバス0で送るとA1のNovel Piano、バス1で送るとB1のFairy Tale Pianoが発音した。B1はスロット1のミュートで発音し、スロット2のミュートで実質無音になった。スロット未割当のバス2・3も実質無音だった。C/Dの割り当て済みスロット、ポートをまたいだ同時発音やCCの配送は未検証。
- 3回ずつの比較で、ホストプロセスのピークRSS中央値は1インスタンスで約704 MiB、2インスタンスで約839 MiB。2個目の生成・復元・準備は約134〜135 ms。この比較では1台にNovel PianoとFairy Tale Piano、2台にNovel Pianoを各1つ使った。先のProgram Table試験と同じ機器での参考値。
- 本体試験でのHALionとGeneralUser GSの混在は既存のPChannel別インスタンス構成を使用した。同じインスタンスを複数PChannelから共有する配線と、補助出力の個別書き出しは独立ホストでの検証範囲。

## 再現資料

`/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/halion-7-followup-2026-11-24/`の`src/`に試験ソース、`results/`に状態・JSON・WAVを保存した。ビルドは同ディスクの`build/halion-7-followup-2026-11-24/`。`run_followup.py`で条件を実行し、`verify-followup.py`で切り替え・保持・オートメーション・バス振り分け・本体WAVを照合した。`results/verified-followup.json`に測定値がある。製品ソースへの変更は行っていない。実際の音響録音・聴取は今回の検証に含まない。

2026-12-07の追加試験では、MediaBay索引の名前と識別子、LuaからのProgram Table登録、ホストのMIDI CCと名前付きオートメーションによる選択を検証した。[HALion Sonic 7とHALion 7の音色一覧・スロット選択](halion-preset-interfaces-2026-12-07.md)
