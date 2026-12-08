# HALionの追加出力と分割WAV

2026-12-08。macOS、JUCE 9.0.5、HALion 7とHALion Sonic 7のVST3は7.5.10.1206。標準音源1台から同じ処理ブロックのメインと追加出力を取り出し、ライブミックスと範囲書き出しへ接続した。[連携拡張計画](../plans/macos-halion-integration-expansion-plan.md#2-追加出力を受けて分割wavにする)

## 出力設定

HALion側のSlot／Zone／AUXの物理出力をMultiに保持する。Producerでは **表示 → HALion ミキサー → オーディオ出力** で、各ステレオバスの表示名、ライブミックスへの追加、分割WAVの対象を設定する。Projectにはバスのインデックスとプラグインから取得した名前を併記する。保存した名前が変わった場合は出力一覧で確認できる。従来のProjectはMasterで再演奏する。[Slotの出力設定](https://www.steinberg.help/r/halion/7.5/en/halion/topics/managing_sounds/slot_controls_r.html) · [ラックの出力処理](../../apps/desktop/src/playback/PluginRack.cpp)

**Export Audio → Outputs → Mix and HALion buses** を選ぶと、通常のミックスWAVと選択済みのバスWAVを同じレンダーから作る。各バスのWAVにはHALionが返したステレオ信号を収める。モニターの選択はミックスに適用する。バスのファイル名には番号と表示名を付ける。全ファイルが揃った時点で確定し、既存ファイルと衝突した場合は今回の出力を取り消す。[音声書き出し](../../apps/desktop/src/playback/AudioExport.cpp) · [ファイルの確定処理](../../modules/formats/src/pcm_wave_output.cpp)

## 通常Releaseの書き出し

独立ホストで使用したMultiをProducerの作業コピーに移し、同じ合成音色をA1とA2に配置した。A1はMaster、A2はOut 2に出力する。120 BPMの4秒に、A1だけ、A2だけ、両方の3区間を置いた。通常Releaseをそれぞれ別起動して全区間と途中区間を比較した。[元の独立ホスト試験](halion-integration-opportunities-2026-12-08.md#追加オーディオ出力とwav)

| WAV | A1単独のピーク | A2単独のピーク | 両方のピーク |
| --- | ---: | ---: | ---: |
| Master | 8,962 LSB | 0 | 8,962 LSB |
| Out 2 | 0 | 8,962 LSB | 8,962 LSB |
| ミックス | 8,962 LSB | 8,962 LSB | 17,921 LSB |

3本とも48 kHzステレオで192,000フレーム。同じレンダーで得た両バスの和とミックスの最大差は1 LSB。1,152〜4,608 tickの範囲WAVは、3本とも全区間WAVの対応サンプルと一致した。Masterだけ、Out 2だけをモニターしたミックスは対応するバスWAVと一致した。出力設定を追加する前のProjectもMasterと一致した。名前を書き換えた出力が指定された場合は、分割WAVを作る前に失敗を報告した。

## 出力設定画面とSonic 7の再演奏

製品と同じ出力設定画面を組み込んだ検証アプリを使い、HALion 7ではMaster／Out 2、Sonic 7ではHS Main／HS Out 2を選んだ。追加出力に任意の表示名を付け、両バスを再生・書き出しの対象にしてProjectを保存した。HALion 7を通常Releaseで開き直すと、新しい名前で保存されたWAVとミックスのPCMが、先の2バス試験と全サンプル一致した。

Sonic 7のGM MultiではSlot 1をエディターからOut 2に送り、Slot 2をMainにした。Projectに保存し、通常Releaseを別起動して8秒の全区間と384〜6,912 tickの範囲を書き出した。

| WAV | Slot 1単独のピーク | Slot 2単独のピーク |
| --- | ---: | ---: |
| HS Main | 0 | 5,647 LSB |
| HS Out 2 | 5,433 LSB | 0 |
| ミックス | 5,433 LSB | 5,647 LSB |

全区間の3本は48 kHzステレオで384,000フレーム。両バスの和とミックスは全サンプルで一致した。範囲の3本は各204,000フレームで、対応する全区間のサンプルとの最大差は1 LSB。別起動のCore Audio callbackでも両Slotの発音区間を照合した。[Sonicの配線画面](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-outputs.cMYher/sonic-routed/routed.png) · [PCM照合結果](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-outputs.cMYher/verified.json)

## HALion 7のGMドラム、共有AUXとポートB

GMピアノをMaster、A10の **[GM 129] Stereo GM Kit** をOut 2へ送った。別起動の48 kHzステレオWAVで、ピアノの発音区間はMaster 5,591 LSB／Out 2 0、ドラムが入る区間はピアノの減衰を含めてMaster 106 LSB／Out 2 11,560 LSBだった。全区間は240,000フレーム、範囲は192,000フレーム。同じレンダーのミックスとバスの和は最大1 LSB差だった。[GMドラムのProjectとWAV](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-outputs.cMYher/three-final)

共有リバーブを実測済みのProjectを複製し、HALionの **Mixer → AUX** で **AUX FX 1** の出力をOut 3へ切り替えて保存した。通常Releaseを開き直し、同じ区間の残響を比較すると、変更前のMasterは57.09 LSB RMS、変更後はMaster 0、Out 3とミックスがともに57.09だった。Out 3の全区間ピークは3,054 LSB。バスの和とミックスの最大差は1 LSBだった。先に試した別のMultiではOut 3が無音だったため、残響を確認済みのMultiと同じSequenceで検証した。Luaの `setOutputBus` で共有AUXを変更する試行は、同じ親では出力先が信号経路の後ろに必要というエラーを返した。画面の出力セレクターで設定できた。[SteinbergのAUX出力設定](https://www.steinberg.help/r/halion/7.5/en/halion/topics/mixing/output_assignment_of_an_aux_bus_changing_t.html) · [別起動した残響試験](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-outputs.cMYher/aux-original)

このProjectにA10のGMキットを追加し、Masterのピアノ、Out 2のドラム、Out 3のリバーブを同じ演奏から取り出した。0〜0.5秒のピークは各バス2,018、0、1,798 LSB。2〜2.5秒は0、9,914、17 LSBで、ドラムと前のピアノの残響を別ファイルで確認できた。全区間384,000フレームで、3バスの和とミックスの最大差は1 LSBだった。別起動で書き出した1〜5.5秒の216,000フレームは、ミックスを含む4本すべてが全区間の対応サンプルと一致した。[3系統のProjectとWAV](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-outputs.cMYher/aux-combined)

ポートA1のピアノとポートB2の `All Bars` をOut 4に設定し、4秒のBand境界をまたいで通常Releaseから書き出した。Out 4の切替前PCMは、切替後のノートを除いた対照と最大1 LSB差で、切替前の保持音を除いた対照は同じ位置で無音だった。4.53〜4.74秒では、旧音だけの対照が1 LSB以下になり、両音を含むProjectのOut 4は4,596 LSBだった。3.5〜6秒の範囲WAVにも切替前後の信号が入った。ポートA／Bの同一出力は両Slotを設定したMultiで確認した。[ドラム・AUX・A/Bの数値](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-outputs.cMYher/verified-halion-routing.json)

## ライブミックスと回帰試験

通常Releaseの48 kHz Core Audio callbackで、Masterのみ、Out 2のみ、両方の3通りを照合した。Masterを選んだ場合はA2単独区間、Out 2を選んだ場合はA1単独区間のピークが0になった。両方を選んだ場合は、単独区間のピークが約0.273、両方の区間が約0.546だった。Out 2単独は初回の起動で再生開始に至らず、別起動の再試行で照合した。[測定と比較](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-outputs.cMYher/verified.json)

Releaseの全CTest 161件が通過した。分割WAVの取消し、確定中に最後のファイル名が衝突した場合の巻き戻し、再試行をテストに含めた。Layer／ZoneがSlotと別の出力先を使う構成は後続の実機試験で照合した。[Layer／Zoneの実測](halion-expansion-zone-outputs-2026-12-08.md) · [CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-outputs.cMYher/ctest-release.log) · [チェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-outputs.cMYher/SHA256SUMS)

## 動的に割り当てたB Slotの出力継承

Band切替用のB SlotにProgramを読み込むとき、Producerは対応するA Slotの番号も送る。HALion 7のローダーはProgramの割り当て後にA Slotの出力をB Slotへ設定し、設定された出力を照合してから応答する。準備済みの記録には元のA Slotも保持する。同じB Slotが別のPChannel用に選ばれた場合は出力を設定し直す。HALion 7のエディターを閉じた後も次の演奏で照合し直す。旧ローダーの応答を受けた場合はMultiの配線を使用し、ステータス欄に確認が必要なA／Bの番号を表示する。[Luaローダー](../../apps/desktop/assets/HalionLoader.lua) · [Producerの準備処理](../../apps/desktop/src/appearance/PluginInstruments.cpp) · [HALion ScriptのBus API](https://steinbergmedia.github.io/halion-script-api/HALion-Script/pages/Bus.html#getoutputbus)

A1をOut 4、B2をOut 5にした同じMultiとSegmentを、従来ローダーと出力継承版で別起動して分割WAVを書き出した。4秒でBandが切り替わる。切替前のOut 4の最大サンプル差は1 LSB。旧ローダーでは切替後の音がOut 5へ入り、出力継承版ではOut 4に入った。切替直後の保持音はどちらもOut 4に残った。

| 全区間WAV（48 kHz、384,000フレーム） | 3.79〜3.97秒 | 4.03〜4.23秒 | 4.53〜4.74秒 |
| --- | ---: | ---: | ---: |
| 従来ローダーのOut 4 | 4,625 LSB | 3,610 LSB | 1 LSB |
| 従来ローダーのOut 5 | 0 LSB | 6,037 LSB | 6,794 LSB |
| 出力継承版のOut 4 | 4,625 LSB | 5,596 LSB | 6,933 LSB |
| 出力継承版のOut 5 | 0 LSB | 0 LSB | 0 LSB |

同じProjectを通常Releaseで再生して保存し、B2の準備済み情報にA1が記録されたことを確認した。別起動して5,376〜9,216 tickを書き出した範囲WAVは各120,000フレーム。Out 4の切替後のピークは4,539 LSBで、Out 5は全区間無音だった。全区間WAVのバス合計とミックスの差は出力継承版で最大1 LSB。

同梱するプリセットはSteinberg SDKのホストからHALion 7自身に再保存させ、埋め込まれたLuaとリポジトリのソースを照合した。同梱プリセットから新規ラックを初期化した場合と、配線を保存済みのProjectの両方で、切替後も48 kHzのCore Audio callbackに発音を確認した。Releaseの全CTest 161件が通過した。後続の試験では、Layer／Zoneを個別に配線したProgramでもBand切替時の保持音と出力先を確認した。[Layer／ZoneのBand切替](halion-expansion-zone-outputs-2026-12-08.md#programとして読み込むband切替) · [計測値とPCM照合](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-alternate-output.VHtNbZ/verified.json) · [CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-alternate-output.VHtNbZ/ctest-release.log) · [保管資料のチェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-alternate-output.VHtNbZ/SHA256SUMS)

## 最新Releaseの画面で分割WAVを取り消して再試行

統合受入で作成したHALion 7 Projectのコピーで、Segmentを240秒に延長し、**ファイル → オーディオを書き出し… → Mix and HALion buses** を選んだ。ミックスと3バスの一時ファイルにそれぞれPCMが入った時点で **Cancel Export** を押した。進捗表示が閉じた後、一時ファイルと最終WAVはどちらも0件だった。[取消し時点のファイルサイズ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-split-export-recovery.OBdgFXCk/cancel-while-rendering.json)

次に、Reverbの出力先に同名ファイルを置いて同じ名前で試した。Producerは分割WAVの新しい名前を求め、既存ファイルの内容は一致し、ほかの出力も生成されなかった。そのファイルを別名に移し、同じ出力先に0〜12,288 tickを書き出すと、4本とも48 kHz、16 bit、ステレオ、384,000フレームで揃った。3バスを合計したPCMとミックスの最大差は1 LSBだった。以前の同じ区間との比較では、DrumsとReverbの全区間、MainとミックスのBand切替前の区間がサンプル単位で一致した。[名前の競合を示した画面](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-split-export-recovery.OBdgFXCk/conflict-error-ax.txt) · [再試行の検証値](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-split-export-recovery.OBdgFXCk/verified.json)
