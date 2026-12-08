# HALion 7のLayer／Zone出力とBand切替

2026-12-08。macOS 15.8.3 arm64、JUCE 9.0.5、HALion 7 VST3 7.5.10.1206。計画2.1の残件として、同じProgram・同じPChannelの音をLayerとZoneの設定で別バスへ送り、通常ReleaseのCore Audioと分割WAVで照合した。[HALionのバス階層](https://www.steinberg.help/r/halion/7.5/en/halion/topics/mixing/audio_busses_c.html) · [連携拡張計画](../plans/macos-halion-integration-expansion-plan.md#2-追加出力を受けて分割wavにする)

## 出力経路と保存

HALionの公開Lua APIを独立VST3ホストから使って、合成音色のProgramを組み立てた。A1はMaster、E4を含むLayerのバスはOut 2に設定した。同じLayer内のG4のZoneからOut 3へ直接送り、C4はProgramとSlotの既定経路でMasterへ送った。検証用スクリプトの代わりに製品のProgramローダーを戻したMultiをProjectに保存した。[Zoneの出力設定](https://www.steinberg.help/r/halion/7.5/en/halion/topics/editing_zones/sound_editor_amplifier_section_r.html) · [LuaのZone出力API](https://steinbergmedia.github.io/halion-script-api/HALion-Script/pages/Zone.html#setoutputbus)

通常Releaseを別起動して48 kHzステレオで書き出した。表の値は16 bit PCMのピーク。単音は順に0.25秒、1.50秒、2.75秒から、3音同時は4秒から鳴らした。

| ファイル | C4だけ | E4だけ | G4だけ | 3音同時 |
| --- | ---: | ---: | ---: | ---: |
| Master | 8,147 | 0 | 0 | 8,147 |
| Out 2 | 0 | 8,147 | 0 | 8,147 |
| Out 3 | 0 | 0 | 8,147 | 8,147 |
| ミックス | 8,147 | 8,147 | 8,147 | 24,079 |

全区間の4本は288,000フレーム。1,536〜8,448 tickの範囲WAVは各216,000フレームで、全区間の対応サンプルと一致した。3バスの和とミックスの最大差は1 LSB。通常ReleaseからProjectを再保存して別起動したWAVも4本すべて一致した。Core Audio callbackでは、各バスだけを選んだ3条件と全バスを選んだ条件を確認した。各単独出力の発音ピークは約0.249で、対象外の単音区間は0だった。

## Programとして読み込むBand切替

3.5秒のBand切替で、同じ配線を持つ単体ProgramをポートBの別Slotへ読み込んだ。3.57〜3.84秒には切替前から保持していたE4がOut 2で8,147 LSB、新しいG4がOut 3で8,147 LSB。Masterは0だった。両音のリリース後に無音になり、続くE4はOut 2、C4はMasterで鳴った。全区間と範囲の比較では、各区間の出力先と無音が一致し、各単音区間のRMS差は1%未満だった。初回の全区間WAVとは波形に差があり、全区間をもう一度別起動で書き出したWAVの該当部分は範囲WAVと4本ともサンプル単位で一致した。

HALionのLuaで保存形式を省略すると、Programのオブジェクトを渡してもLayer形式で書き出された。LayerとProgramの両方に `Prog` チャンクがあった。Layer形式では `loadPresetAsync` が要素を返しても、Slotに割り当てる `setProgram` が拒否した。`savePreset` でHALion 7のProgram形式を明示して生成したファイルでBand切替が成立した。[Steinbergの保存形式](https://steinbergmedia.github.io/halion-script-api/HALion-Script/pages/savePreset.html)

ProducerはHALion 7の単体ファイルについて、メタデータが明示する `program/layer` を音色選択時に検出し、HALionでProgramとして保存するよう案内する。メタデータを持たない従来のファイルにも、既存のクラスIDとチャンク構造の照合を使う。修正したReleaseで、正しいProgramのWAVは出力先と保持音が先の試験に一致した。同じ音のLayerファイルを指定したProjectでは、形式と保存方法を案内して書き出しを中止した。[単体プリセットの判定](../../apps/desktop/src/playback/HalionPresetCatalog.cpp) · [Releaseの拒否ログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-zone-outputs.ArFRJ92K/invalid-layer/rejection.log)

修正したReleaseのCTestは163件通過した。再リンク試験では、付加情報のあるProgramと旧形式のProgramを候補に出し、HALion 7のLayerを除外して再リンクも拒否することを確認した。測定対象はCore Audio callbackとWAV。物理出力の録音と聴取は統合受入で扱う。[波形の照合](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-zone-outputs.ArFRJ92K/verified.json) · [CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-zone-outputs.ArFRJ92K/ctest-verified.log) · [Projectと再現資料](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-zone-outputs.ArFRJ92K)
